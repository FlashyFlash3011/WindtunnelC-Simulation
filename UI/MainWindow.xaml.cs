using System;
using System.Windows;
using WindtunnelBridge;
using WindtunnelUI.ViewModels;

namespace WindtunnelUI {

public partial class MainWindow : Window {

    private readonly MainViewModel _vm;

    public MainWindow() {
        InitializeComponent();
        _vm = new MainViewModel();
        DataContext = _vm;

        // Wire the viewport's EngineReady event — fires once the child HWND
        // is created and the native engine has been successfully initialised.
        Viewport.EngineReady += OnEngineReady;

        Closed += OnClosed;
    }

    private void OnEngineReady(EngineWrapper engine) {
        _vm.AttachEngine(engine);

        // Push initial parameter values into the engine right away
        engine.SetWindSpeed(_vm.WindSpeed);
        engine.SetViscosity(_vm.Viscosity);
        engine.SetActiveField(_vm.ActiveField);
        engine.SetSliceAxis(_vm.SliceAxis);
        engine.SetSlicePosition(_vm.SlicePosition);
        engine.SetParticleCount(_vm.ParticleCount);
        engine.ShowParticles(_vm.ShowParticles);
        engine.ShowSlice(_vm.ShowSlice);
        engine.SetGizmoMode(_vm.GizmoMode);
    }

    private void OnClosed(object? sender, EventArgs e) {
        _vm.Dispose();
    }
}

}
