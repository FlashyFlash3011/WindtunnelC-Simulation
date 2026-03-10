using System.Windows;

namespace WindtunnelUI {

public partial class App : Application {
    protected override void OnStartup(StartupEventArgs e) {
        base.OnStartup(e);
        // Global unhandled exception handler — surface native OpenGL errors visibly.
        DispatcherUnhandledException += (_, ex) => {
            MessageBox.Show($"Unhandled exception:\n{ex.Exception.Message}\n\n{ex.Exception.StackTrace}",
                "Windtunnel – Fatal Error", MessageBoxButton.OK, MessageBoxImage.Error);
            ex.Handled = true;
            Shutdown(1);
        };
    }
}

}
