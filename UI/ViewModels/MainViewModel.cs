using System;
using System.Collections.ObjectModel;
using System.Windows;
using System.Windows.Input;
using System.Windows.Threading;
using Microsoft.Win32;
using WindtunnelBridge;
using WindtunnelUI.Commands;

namespace WindtunnelUI.ViewModels {

public class MainViewModel : ViewModelBase, IDisposable {

    // ── Engine ──────────────────────────────────────────────────────────────
    private EngineWrapper? _engine;

    public void AttachEngine(EngineWrapper engine) {
        _engine = engine;
        _engine.StatsUpdated     += OnStatsUpdated;
        _engine.TransformChanged += OnTransformChanged;
        _engine.ObjectSelected   += OnObjectSelected;
    }

    // ── Stats ────────────────────────────────────────────────────────────────
    private int    _stepCount;
    private double _reynolds;
    private double _simTime;
    private double _frameTimeMs;

    public int    StepCount   { get => _stepCount;   private set => SetField(ref _stepCount,   value); }
    public double Reynolds    { get => _reynolds;    private set => SetField(ref _reynolds,    value); }
    public double SimTime     { get => _simTime;     private set => SetField(ref _simTime,     value); }
    public double FrameTimeMs { get => _frameTimeMs; private set => SetField(ref _frameTimeMs, value); }

    // ── Simulation controls ──────────────────────────────────────────────────
    private bool   _isPlaying;
    private double _windSpeed  = 10.0;
    private double _viscosity  = 1e-5;

    public bool IsPlaying {
        get => _isPlaying;
        private set => SetField(ref _isPlaying, value);
    }

    public double WindSpeed {
        get => _windSpeed;
        set {
            if (SetField(ref _windSpeed, value))
                _engine?.SetWindSpeed(value);
        }
    }

    public double Viscosity {
        get => _viscosity;
        set {
            if (SetField(ref _viscosity, value))
                _engine?.SetViscosity(value);
        }
    }

    // ── Visualisation ────────────────────────────────────────────────────────
    private int    _activeField   = 0;
    private int    _sliceAxis     = 1;
    private double _slicePosition = 0.5;
    private int    _particleCount = 2000;
    private bool   _showParticles = true;
    private bool   _showSlice     = true;
    private int    _gizmoMode     = 0;

    public int    ActiveField   { get => _activeField;   set { if (SetField(ref _activeField,   value)) _engine?.SetActiveField(value);   } }
    public int    SliceAxis     { get => _sliceAxis;     set { if (SetField(ref _sliceAxis,     value)) _engine?.SetSliceAxis(value);     } }
    public double SlicePosition { get => _slicePosition; set { if (SetField(ref _slicePosition, value)) _engine?.SetSlicePosition(value); } }
    public int    ParticleCount { get => _particleCount; set { if (SetField(ref _particleCount, value)) _engine?.SetParticleCount(value); } }
    public bool   ShowParticles { get => _showParticles; set { if (SetField(ref _showParticles, value)) _engine?.ShowParticles(value);    } }
    public bool   ShowSlice     { get => _showSlice;     set { if (SetField(ref _showSlice,     value)) _engine?.ShowSlice(value);        } }
    public int    GizmoMode     { get => _gizmoMode;     set { if (SetField(ref _gizmoMode,     value)) _engine?.SetGizmoMode(value);     } }

    // ── Scene objects ────────────────────────────────────────────────────────
    public ObservableCollection<SceneObjectViewModel> SceneObjects { get; } = new();

    private SceneObjectViewModel? _selectedObject;
    public SceneObjectViewModel? SelectedObject {
        get => _selectedObject;
        set {
            if (_selectedObject != null) {
                _selectedObject.Selected = false;
                _engine?.SetObjectSelected(_selectedObject.Id, false);
            }
            SetField(ref _selectedObject, value);
            if (_selectedObject != null) {
                _selectedObject.Selected = true;
                _engine?.SetObjectSelected(_selectedObject.Id, true);
            }
        }
    }

    // ── Commands ─────────────────────────────────────────────────────────────
    public ICommand PlayPauseCommand     { get; }
    public ICommand ResetCommand         { get; }
    public ICommand AddSphereCommand     { get; }
    public ICommand AddBoxCommand        { get; }
    public ICommand LoadMeshCommand      { get; }
    public ICommand RemoveObjectCommand  { get; }

    public MainViewModel() {
        PlayPauseCommand    = new RelayCommand(OnPlayPause);
        ResetCommand        = new RelayCommand(OnReset);
        AddSphereCommand    = new RelayCommand(OnAddSphere);
        AddBoxCommand       = new RelayCommand(OnAddBox);
        LoadMeshCommand     = new RelayCommand(OnLoadMesh);
        RemoveObjectCommand = new RelayCommand(OnRemoveObject, () => SelectedObject != null);
    }

    // ── Command handlers ──────────────────────────────────────────────────────
    private void OnPlayPause() {
        if (_engine == null) return;
        if (_isPlaying) { _engine.Pause(); IsPlaying = false; }
        else            { _engine.Play();  IsPlaying = true;  }
    }

    private void OnReset() {
        _engine?.Reset();
        IsPlaying = false;
    }

    private void OnAddSphere() {
        if (_engine == null) return;
        uint id = _engine.AddSphere(2.0, 0.5, 0.5, 0.2);
        if (id != uint.MaxValue) {
            string name = _engine.GetObjectName(id);
            SceneObjects.Add(new SceneObjectViewModel(id,
                string.IsNullOrEmpty(name) ? $"Sphere {id}" : name));
        }
    }

    private void OnAddBox() {
        if (_engine == null) return;
        uint id = _engine.AddBox(2.0, 0.5, 0.5, 0.3, 0.3, 0.3);
        if (id != uint.MaxValue) {
            string name = _engine.GetObjectName(id);
            SceneObjects.Add(new SceneObjectViewModel(id,
                string.IsNullOrEmpty(name) ? $"Box {id}" : name));
        }
    }

    private void OnLoadMesh() {
        if (_engine == null) return;
        var dlg = new OpenFileDialog {
            Title  = "Load Mesh",
            Filter = "Mesh files (*.obj;*.stl)|*.obj;*.stl|All files (*.*)|*.*"
        };
        if (dlg.ShowDialog() != true) return;
        uint id = _engine.LoadMesh(dlg.FileName);
        if (id != uint.MaxValue) {
            string name = _engine.GetObjectName(id);
            SceneObjects.Add(new SceneObjectViewModel(id,
                string.IsNullOrEmpty(name)
                    ? System.IO.Path.GetFileNameWithoutExtension(dlg.FileName)
                    : name));
        } else {
            MessageBox.Show("Failed to load mesh. Check file format.", "Load Error",
                MessageBoxButton.OK, MessageBoxImage.Warning);
        }
    }

    private void OnRemoveObject() {
        if (_engine == null || SelectedObject == null) return;
        uint id = SelectedObject.Id;
        SceneObjects.Remove(SelectedObject);
        SelectedObject = null;
        _engine.RemoveObject(id);
    }

    // ── Engine callbacks (arrive on non-UI thread) ────────────────────────────
    private void OnStatsUpdated(int step, float t, float re, float ms) {
        Application.Current?.Dispatcher.BeginInvoke(DispatcherPriority.Background, () => {
            StepCount   = step;
            SimTime     = t;
            Reynolds    = re;
            FrameTimeMs = ms;
        });
    }

    private void OnTransformChanged(uint id, float[] mat) {
        // Transform updates reflected visually via gizmo; no panel update needed.
    }

    private void OnObjectSelected(uint id) {
        Application.Current?.Dispatcher.BeginInvoke(DispatcherPriority.Normal, () => {
            foreach (var obj in SceneObjects) {
                if (obj.Id == id) { SelectedObject = obj; return; }
            }
        });
    }

    // ── IDisposable ───────────────────────────────────────────────────────────
    public void Dispose() {
        if (_engine != null) {
            _engine.StatsUpdated     -= OnStatsUpdated;
            _engine.TransformChanged -= OnTransformChanged;
            _engine.ObjectSelected   -= OnObjectSelected;
        }
    }
}

}
