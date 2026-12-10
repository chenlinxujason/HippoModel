function [R_total,Rxy,Ryx] = ReBaCCA(U,V,r,origX,origY,type)

% U: aligned LDOne (CCA)
% V: aligned LDtwo (CCA)
% r: can be rA or rB
% origX: data matrix X
% origY: data matrix Y


%[A, B, r, U, V] = canoncorr(X, Y);

if strcmp(type,'plus')
    for iDim=1:length(r)
        %Rx=zeros(size(X,2),1);
        %Ry=zeros(size(Y,2),1);

        Rx=zeros(size(U,2),1);
        Ry=zeros(size(V,2),1);
        %for jCol=1:size(origX,2)% jCol: neuron index of firing rate
        for jCol=1:size(origX,2)% jCol: neuron index of firing rate
            Rx(jCol)=corr(U(:,iDim),origX(:,jCol));
        end

        %for jCol=1:size(origY,2)
        for jCol=1:size(origY,2)
            Ry(jCol)=corr(V(:,iDim),origY(:,jCol));
        end
        RxAvg(iDim,1)=mean(Rx.^2);
        RyAvg(iDim,1)=mean(Ry.^2);
    end
    
    Rxy=RxAvg;
    Ryx=RyAvg;
    R_total=r*(Rxy+Ryx)/2;    % First way
end

if strcmp(type,'multiply')
    for iDim=1:length(r)% iDim is the PC index, PC1,PC2,...,old
   
        Rx=zeros(size(origX,2),1);
        Ry=zeros(size(origY,2),1);
        
         %% Xiang's method - compute correlation coefficient without intercept
        for jCol=1:size(origX,2)% jCol: neuron index of firing rate
            Rx(jCol)=corr(U(:,iDim),origX(:,jCol));
        end
        for jCol=1:size(origY,2)
            Ry(jCol)=corr(V(:,iDim),origY(:,jCol));
        end
        
        Rx_idx = ~isnan(Rx) & ~isinf(Rx); %& Rx >= 0;
        Ry_idx = ~isnan(Ry) & ~isinf(Ry); %& Ry >= 0;
        Rx = Rx(Rx_idx);
        Ry = Ry(Ry_idx);

        RxAvg(iDim,1)=mean(Rx.^2);
        RyAvg(iDim,1)=mean(Ry.^2);
        
        %% My method - first use linear model with intercept then calculate r
%         for jCol=1:size(origX,2)% jCol: neuron index of firing rate
%             lmx = fitlm(U(:,iDim),origX(:,jCol)); % Create a linear regression model    
%             Rx(jCol) = lmx.Rsquared.Ordinary;
%         end
%         for jCol=1:size(origY,2)
%             lmy = fitlm(V(:,iDim),origY(:,jCol)); % Create a linear regression model    
%             Ry(jCol) = lmy.Rsquared.Ordinary;
%         end
%         
%         Rx_idx = ~isnan(Rx) & ~isinf(Rx); %& Rx >= 0;
%         Ry_idx = ~isnan(Ry) & ~isinf(Ry); %& Ry >= 0;
%         Rx = Rx(Rx_idx);
%         Ry = Ry(Ry_idx);  
% 
%         RxAvg(iDim,1)=mean(Rx);% lm.Rsquared.Ordinary alredy involve .^2
%         RyAvg(iDim,1)=mean(Ry);% lm.Rsquared.Ordinary alredy involve .^2
%     
    end

    Rxy=RxAvg;
    Ryx=RyAvg;
    
    weight=geomean([Rxy';Ryx']);%square root Rxy*square root Ryx
    R_total=r*weight';

end

end