"""CPU-only integration checks using synthetic data, never biological validation."""
import csv
import json
import tempfile
import unittest
from pathlib import Path
import numpy as np
from prepare_dg_runs import set_value, tomllib
from dg_surrogate.data import load_optimization_runs, load_run, split_runs, write_json
from dg_surrogate.train import train, test as score_test, load_bundle
from dg_surrogate.recommend import recommend, verify

ROOT = Path(__file__).resolve().parents[1]


def fixture(root, count=5):
    """Six synthetic parameters, fourteen features, independent run draws."""
    names = [f'pathway_{i}' for i in range(6)]
    features = ['fr_' + g for g in ['DG_GC', 'DG_MC', 'DG_BC', 'DG_AAC', 'DG_BCCCK',
                                     'DG_HICAP', 'DG_HIPP', 'DG_MOPP', 'DG_TML']]
    features += ['corr_DG_GC', 'theta_ratio', 'beta_ratio', 'gamma_ratio', 'two_hz_ratio']
    meta = {'schema_version': 1, 'region': 'DG', 'scale_denominator': 500,
            'simulation_seed': 42, 'parameter_kind': 'pathway_scaling_factor',
            'state_policy': 'continuous_5s_settle_10s_record_inputs_rewound',
            'connection_delay_rng': 'original_random_device_unseeded',
            'parameter_names': names, 'feature_names': features, 'baseline_weights': [0.1]*6,
            'lower_bounds': [0.1]*6, 'upper_bounds': [10.0]*6, 'data_files': []}
    base = (ROOT / 'config/hippomodel_optimization.toml').read_text()
    for run in range(count):
        folder = root / f'run_{run}'
        folder.mkdir(parents=True)
        write_json(folder / 'metadata.json', {**meta, 'simulation_seed': run})
        write_json(folder / 'group_sizes.json', {'DG_GC': 2400})
        (folder / 'config.toml').write_text(set_value(base, 'simulation', 'seed', run))
        rng = np.random.default_rng(run)
        x = np.exp(rng.uniform(-0.8, 0.8, size=(150, 6)))
        x[0] = 1.0 # intentional shared baseline; must not leak across splits
        z = np.log(x)
        y = np.column_stack([2 + z[:, i % 6] * 0.5 for i in range(9)] +
                            [0.4 + z[:, i % 6] * 0.08 for i in range(5)])
        with (folder / 'evaluations.csv').open('w', newline='') as stream:
            w = csv.writer(stream)
            w.writerow(['eval_id', 'phase', 'valid_features', 'total_loss'] + ['w_' + n for n in names] + features)
            for i in range(len(x)):
                w.writerow([i+1, 'nm', 0 if i == 1 else 1, 123.0, *x[i], *y[i]])
    return meta


class WorkflowTests(unittest.TestCase):
    def test_config_preserves_original(self):
        text = (ROOT / 'config/hippomodel_optimization.toml').read_text()
        old = tomllib.loads(text)
        text = set_value(text, 'simulation', 'seed', 98)
        text = set_value(text, 'dataset', 'directory', '/tmp/new data')
        text = set_value(text, 'dataset', 'weights_file', '')
        new = tomllib.loads(text)
        self.assertEqual(new['simulation']['seed'], 98)
        self.assertEqual(new['loss'], old['loss'])
        self.assertEqual(new['paths'], old['paths'])
        self.assertEqual(new['dataset']['directory'], '/tmp/new data')

    def test_end_to_end_and_leakage(self):
        with tempfile.TemporaryDirectory() as temp:
            root = Path(temp)
            meta = fixture(root / 'runs')
            runs = load_optimization_runs(root / 'runs')
            self.assertTrue(all(r['invalid_rows'] == 1 for r in runs))
            split = split_runs(runs, 42, 1, 1)
            self.assertFalse(set(split['train']['runs']) & set(split['test']['runs']))
            self.assertEqual(split['validation']['removed_overlap_rows'], 1)
            self.assertEqual(split['test']['removed_overlap_rows'], 1)
            config = root / 'train.json'
            write_json(config, {'hidden': [24,24], 'epochs': 160, 'patience': 30,
                                'members': 2, 'batch_size': 64})
            model = root / 'model'
            train(root / 'runs', config, model)
            self.assertFalse((model / 'test_metrics.json').exists())
            metrics = score_test(model)
            self.assertTrue(all(v['rmse'] < v['training_mean_baseline_rmse'] * 0.5
                                for v in metrics['metrics'].values()), metrics)
            with np.load(model / 'scalers.npz') as s:
                np.testing.assert_allclose(s['x_mean'], np.log(split['train']['x']).mean(0))
            target = root / 'target.json'
            write_json(target, {'targets': {'fr_DG_GC': {'value':2.05,'tolerance':0.1},
                                             'beta_ratio': {'value':0.4,'tolerance':0.03}},
                                'search': {'starts': 4, 'candidates':2, 'max_iterations':40}})
            rec = recommend(model, target, root / 'candidates')
            self.assertTrue(rec['candidates'])
            self.assertFalse(rec['candidates'][0]['verified_in_carlsim'])
            with (root / 'candidates/candidate_weights.csv').open() as f:
                reader = csv.reader(f); self.assertEqual(next(reader), meta['parameter_names'])
                values = np.asarray(list(reader), dtype=float)
            self.assertTrue(np.all(values >= 0.1) and np.all(values <= 10))
            # Mock an evaluation-only run with known identical measurements.
            check = root / 'verify'; check.mkdir()
            write_json(check / 'metadata.json', meta)
            write_json(check / 'group_sizes.json', {'DG_GC':2400})
            (check / 'config.toml').write_text((root / 'runs/run_0/config.toml').read_text())
            with (check / 'evaluations.csv').open('w', newline='') as f:
                w=csv.writer(f); w.writerow(['eval_id','phase','valid_features','total_loss']+
                                            ['w_'+n for n in meta['parameter_names']]+meta['feature_names'])
                for i,item in enumerate(rec['candidates']):
                    w.writerow([i+1,'candidate',1,1,*values[i],*[item['predicted_features'][n] for n in meta['feature_names']]])
            verify(root / 'candidates/recommendations.json', check, root / 'verification.json')
            self.assertEqual(len(json.loads((root / 'verification.json').read_text())['results']), len(values))
            # A model with different measurement definitions must be rejected.
            p=root / 'runs/run_0/config.toml'
            p.write_text(set_value(p.read_text(),'loss.DG','Bin_Ms',10))
            with self.assertRaisesRegex(ValueError,'incompatible'):
                load_optimization_runs(root / 'runs')

    def test_small_dataset_and_partial_row(self):
        with tempfile.TemporaryDirectory() as temp:
            root=Path(temp); fixture(root,count=2)
            with self.assertRaisesRegex(ValueError,'at least 3'):
                load_optimization_runs(root)
            with (root/'run_0/evaluations.csv').open('a') as f: f.write('200,nm,1\n')
            with self.assertRaisesRegex(ValueError,'incomplete'):
                load_run(root/'run_0')


if __name__ == '__main__':
    unittest.main()
