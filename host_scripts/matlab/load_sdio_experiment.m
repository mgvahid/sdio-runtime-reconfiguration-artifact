function exp = load_sdio_experiment(session_dir)
%LOAD_SDIO_EXPERIMENT Load an SDIO experiment session.
%
% exp = load_sdio_experiment(session_dir)
%
% Returns:
%   exp.manifest
%   exp.identification
%   exp.telemetry
%   exp.events_path
%   exp.session_dir

    if nargin < 1
        error('Session directory is required.');
    end

    session_dir = char(session_dir);

    manifest_path = fullfile(session_dir, 'manifest.json');
    id_path = fullfile(session_dir, 'identification_dataset.csv');
    telemetry_path = fullfile(session_dir, 'telemetry_parsed.csv');
    events_path = fullfile(session_dir, 'events.log');

    if ~isfile(manifest_path)
        error('Missing manifest.json: %s', manifest_path);
    end

    if ~isfile(id_path)
        error('Missing identification_dataset.csv: %s', id_path);
    end

    manifest_text = fileread(manifest_path);
    exp.manifest = jsondecode(manifest_text);

    exp.identification = readtable(id_path);

    if isfile(telemetry_path)
        exp.telemetry = readtable(telemetry_path);
    else
        exp.telemetry = table();
    end

    exp.events_path = events_path;
    exp.session_dir = session_dir;

    fprintf('Loaded SDIO experiment: %s\n', session_dir);
    fprintf('Identification samples: %d\n', height(exp.identification));

    if isfield(exp.manifest, 'validation')
        fprintf('Validation: %d\n', exp.manifest.validation.valid);
    end
end
