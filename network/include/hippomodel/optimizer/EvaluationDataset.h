#pragma once

#include "hippomodel/config/RuntimeConfig.h"
#include "hippomodel/loss/EvaluationResult.h"

#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <locale>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace hippomodel {

// One writer per process/run. Independent of CARLsim; never logs a cached best point.
// Each completed objective evaluation is flushed immediately to its own CSV row.
class EvaluationDataset {
public:
    static const std::vector<std::string>& groups() {
        static const std::vector<std::string> value = {
            "DG_GC", "DG_MC", "DG_BC", "DG_AAC", "DG_BCCCK",
            "DG_HICAP", "DG_HIPP", "DG_MOPP", "DG_TML"};
        return value;
    }

    EvaluationDataset(const RuntimeConfig& cfg, std::vector<std::string> names,
                      std::vector<double> lower, std::vector<double> upper,
                      const std::map<std::string, float>& baseline)
        : dir_(cfg.dataset.directory), names_(std::move(names)),
          lower_(std::move(lower)), upper_(std::move(upper)) {
        if (names_.empty() || names_.size() != lower_.size() || names_.size() != upper_.size())
            throw std::runtime_error("Dataset: parameter names/bounds have inconsistent lengths.");
        for (size_t i = 0; i < names_.size(); ++i) {
            if (!(lower_[i] > 0 && lower_[i] < upper_[i]) || !std::isfinite(upper_[i]))
                throw std::runtime_error("Dataset: invalid bounds for " + names_[i]);
            if (!(baseline.at(names_[i]) > 0) || !std::isfinite(baseline.at(names_[i])))
                throw std::runtime_error("Dataset: invalid baseline for " + names_[i]);
        }
        if (!dir_.parent_path().empty()) std::filesystem::create_directories(dir_.parent_path());
        if (!std::filesystem::create_directory(dir_))
            throw std::runtime_error("Dataset directory already exists; choose a NEW run directory: " + dir_.string());
        std::filesystem::copy_file(cfg.source_config_path, dir_ / "config.toml");
        if (!cfg.dataset.weights_file.empty())
            std::filesystem::copy_file(cfg.dataset.weights_file, dir_ / "candidates_input.csv");
        bool hasPoisson = false;
        bool hasFiles = false;
        for (const auto& [group, input] : cfg.inputs.sources) {
            if (input.poisson_rate_hz) hasPoisson = true;
            else hasFiles = true;
        }
        auto meta = open("metadata.json");
        meta << "{\n\"schema_version\":2,\n\"region\":\"DG\",\n\"scale_denominator\":"
             << cfg.network_scale_denominator << ",\n\"simulation_seed\":" << cfg.simulation.seed
             << ",\n\"parameter_kind\":\"pathway_scaling_factor\","
             // NOTE (2026-12-06, DG settling interval)
             // The first label still reported 5 s after DG settling increased to 10 s.
             // << "\n\"state_policy\":\"continuous_5s_settle_10s_record_inputs_rewound\","
             // NOTE (2026-12-06, measurement time)
             // This label still reported a 10 s recording when DG briefly recorded for 30 s.
             // << "\n\"state_policy\":\"continuous_10s_settle_10s_record_inputs_rewound\","
             // NOTE (2026-12-06, evaluation time): fixed durations in the label could misidentify a run.
             // Read both durations from the same [loss.DG] settings as the evaluator.
             // << "\n\"state_policy\":\"continuous_10s_settle_30s_record_inputs_rewound\","
             << "\n\"state_policy\":\"continuous_" << cfg.evaluation_time.run_time_s << "s_settle_"
             << cfg.evaluation_time.measure_time_s << "s_record"
             << (hasFiles ? "_inputs_rewound" : "") << (hasPoisson ? "_poisson_continuous" : "") << "\","
             // NOTE (2026-12-06, repeated-synapse delay jitter fix)
             // The old label described draws seeded by std::random_device. Record the
             // configured seed policy, integer jitter and final delay limits in metadata.json.
             // << "\n\"connection_delay_rng\":\"original_random_device_unseeded\","
             // Each repeated copy gets a draw of 0 or 1 ms before the final 1-20 ms clamp.
             << "\n\"connection_delay_rng\":\"seeded_simulation_seed_repeat_jitter_int_0_1ms_clamp_1_20\","
             << "\n\"parameter_names\":[";
        for (size_t i = 0; i < names_.size(); ++i) meta << (i ? "," : "") << quote(names_[i]);
        meta << "],\n\"lower_bounds\":"; array(meta, lower_);
        meta << ",\n\"upper_bounds\":"; array(meta, upper_);
        std::vector<double> base;
        for (const auto& name : names_) base.push_back(baseline.at(name));
        meta << ",\n\"baseline_weights\":"; array(meta, base);
        meta << ",\n\"feature_names\":[";
        for (size_t i = 0; i < groups().size(); ++i)
            meta << (i ? "," : "") << quote("fr_" + groups()[i]);
        meta << ",\"corr_DG_GC\",\"theta_ratio\",\"beta_ratio\",\"gamma_ratio\",\"two_hz_ratio\"],"
             << "\n\"data_files\":[";
        fileIdentity(meta, cfg.paths.connectivity_h5);
        for (const auto& [group, input] : cfg.inputs.sources) {
            if (input.poisson_rate_hz) continue;
            meta << ',';
            fileIdentity(meta, input.file);
        }
        meta << "]\n}\n";
        meta.flush();
        rows_ = open("evaluations.csv");
        rows_ << "eval_id,phase,window_start_ms,window_stop_ms,sim_time_ms,valid_features,total_loss,fr_loss_sum,corr_error,beta_error,gamma_error";
        for (const auto& name : names_) rows_ << ",w_" << name;
        for (const auto& group : groups()) rows_ << ",fr_" << group;
        rows_ << ",corr_DG_GC,theta_ratio,beta_ratio,gamma_ratio,two_hz_ratio\n";
        rows_.flush();
    }

    void setPhase(const std::string& phase) {
        if (phase != "baseline" && phase != "simplex" && phase != "nm" &&
            phase != "final" && phase != "candidate") throw std::runtime_error("Invalid dataset phase.");
        phase_ = phase;
    }

    void validateParams(const std::vector<double>& params) const {
        if (params.size() != names_.size()) throw std::runtime_error("Dataset: wrong parameter count.");
        for (double p : params)
            if (!std::isfinite(p) || p <= 0) throw std::runtime_error("Dataset: scales must be finite and positive.");
    }

    void append(const EvaluationResult& r, const std::vector<double>& ratios,
                bool corrValid, int t0, int t1, double simTime) {
        validateParams(r.params);
        if (ratios.size() != 4) throw std::runtime_error("Dataset: expected four raw oscillation ratios.");
        bool valid = corrValid && t1 > t0 && std::isfinite(r.corr_mean_abs);
        for (double v : ratios) valid = valid && std::isfinite(v) && v >= 0;
        for (const auto& g : groups()) {
            valid = valid && std::isfinite(r.mean_firing_rates.at(g)) && r.mean_firing_rates.at(g) >= 0;
        }
        rows_ << ++eval_id_ << ',' << phase_ << ',' << t0 << ',' << t1 << ',' << simTime
              << ',' << (valid ? 1 : 0) << ',' << r.total_loss << ',' << r.firingRateLoss()
              << ',' << r.corr_error << ',' << r.beta_error << ',' << r.gamma_error;
        for (double v : r.params) rows_ << ',' << v;
        for (const auto& g : groups()) rows_ << ',' << r.mean_firing_rates.at(g);
        rows_ << ',' << r.corr_mean_abs;
        for (double v : ratios) rows_ << ',' << v; // CSV nan is retained; valid_features excludes it.
        rows_ << '\n';
        rows_.flush(); // I/O failures throw; never silently continue without training records.
    }

    void writeGroupSizes(const std::map<std::string, std::vector<float>>& locations) const {
        auto out = open("group_sizes.json");
        out << '{';
        bool first = true;
        for (const auto& entry : locations) {
            out << (first ? "" : ",") << quote(entry.first) << ':' << entry.second.size();
            first = false;
        }
        out << "}\n";
    }

    std::vector<std::vector<double>> readCandidates(const std::string& path) const {
        std::ifstream in(path);
        if (!in) throw std::runtime_error("Cannot open candidate CSV: " + path);
        std::string line;
        if (!std::getline(in, line)) throw std::runtime_error("Empty candidate CSV.");
        if (split(line) != names_) throw std::runtime_error("Candidate CSV header must exactly match parameter_names in metadata.json.");
        std::vector<std::vector<double>> values;
        while (std::getline(in, line)) {
            const auto cells = split(line);
            if (cells.size() != names_.size()) throw std::runtime_error("Candidate CSV: incorrect number of columns.");
            std::vector<double> row;
            for (size_t i = 0; i < cells.size(); ++i) {
                size_t used = 0;
                double v = std::stod(cells[i], &used);
                if (used != cells[i].size() || !std::isfinite(v) || v < lower_[i] || v > upper_[i])
                    throw std::runtime_error("Candidate outside original optimizer bounds: " + names_[i]);
                row.push_back(v);
            }
            values.push_back(std::move(row));
        }
        if (values.empty()) throw std::runtime_error("Candidate CSV has no data rows.");
        return values;
    }

private:
    std::filesystem::path dir_;
    std::vector<std::string> names_;
    std::vector<double> lower_, upper_;
    std::ofstream rows_;
    size_t eval_id_ = 0;
    std::string phase_ = "baseline";

    std::ofstream open(const std::string& name) const {
        std::ofstream out;
        out.exceptions(std::ios::failbit | std::ios::badbit);
        out.open(dir_ / name);
        out.imbue(std::locale::classic());
        out << std::setprecision(17);
        return out;
    }
    static void array(std::ostream& out, const std::vector<double>& a) {
        out << '[';
        for (size_t i = 0; i < a.size(); ++i) out << (i ? "," : "") << a[i];
        out << ']';
    }
    static std::string quote(const std::string& text) {
        std::ostringstream out;
        out << '"';
        for (unsigned char c : text) {
            if (c == '"' || c == '\\') out << '\\' << c;
            else if (c < 32) out << "\\u" << std::hex << std::setw(4) << std::setfill('0') << int(c);
            else out << c;
        }
        return out.str() + '"';
    }
    static std::vector<std::string> split(std::string line) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::vector<std::string> result;
        std::istringstream in(line);
        std::string cell;
        while (std::getline(in, cell, ',')) result.push_back(cell);
        if (!line.empty() && line.back() == ',') result.emplace_back();
        return result;
    }
    static void fileIdentity(std::ostream& out, const std::string& path) {
        const auto p = std::filesystem::absolute(path).lexically_normal();
        out << "{\"path\":" << quote(p.string());
        if (std::filesystem::is_regular_file(p))
            out << ",\"size_bytes\":" << std::filesystem::file_size(p)
                << ",\"mtime_ticks\":" << std::filesystem::last_write_time(p).time_since_epoch().count();
        out << '}';
    }
};
} // namespace hippomodel
