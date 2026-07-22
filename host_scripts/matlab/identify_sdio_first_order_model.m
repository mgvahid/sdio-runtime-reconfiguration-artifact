function model = identify_sdio_first_order_model(exp)
%IDENTIFY_SDIO_FIRST_ORDER_MODEL Identify v(k+1)=a*v(k)+b*u(k).

    data = exp.identification;

    enabled = data.control_enabled == 1;
    data = data(enabled, :);

    v = data.filtered_speed;
    u = data.duty;
    t = data.time_s;

    if height(data) < 5
        error('Not enough enabled samples for identification.');
    end

    y = v(2:end);
    Phi = [v(1:end-1), u(1:end-1)];

    theta = Phi \ y;

    a = theta(1);
    b = theta(2);

    yhat = Phi * theta;
    err = y - yhat;

    model.a = a;
    model.b = b;
    model.mae = mean(abs(err));
    model.rmse = sqrt(mean(err.^2));
    model.samples = length(y);

    if length(t) > 1
        model.Ts_mean = mean(diff(t));
    else
        model.Ts_mean = NaN;
    end

    fprintf('Identified SDIO first-order model:\n');
    fprintf('v(k+1) = %.6f*v(k) + %.6f*u(k)\n', a, b);
    fprintf('Samples: %d\n', model.samples);
    fprintf('Mean Ts: %.6f s\n', model.Ts_mean);
    fprintf('MAE: %.6f\n', model.mae);
    fprintf('RMSE: %.6f\n', model.rmse);
end
