function H_X= diracfunc(vpeak,x,iter)
% vpeak: peak value; iter: iterate time;
    if x >= vpeak
        % H_X=1/(1/iter);% works; modify delat function integral value based on iteration time
        H_X=iter;
    else
        H_X=0;
    end
end