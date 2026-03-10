using System;
using System.Globalization;
using System.Windows;
using System.Windows.Data;

namespace WindtunnelUI.Converters {

[ValueConversion(typeof(bool), typeof(Visibility))]
public class BoolToVisibilityConverter : IValueConverter {
    public object Convert(object value, Type targetType, object parameter, CultureInfo culture) {
        bool b = value is bool bv && bv;
        bool invert = parameter is string s && s == "Invert";
        if (invert) b = !b;
        return b ? Visibility.Visible : Visibility.Collapsed;
    }
    public object ConvertBack(object value, Type targetType, object parameter, CultureInfo culture) {
        bool b = value is Visibility v && v == Visibility.Visible;
        bool invert = parameter is string s && s == "Invert";
        return invert ? !b : b;
    }
}

[ValueConversion(typeof(bool), typeof(string))]
public class PlayPauseConverter : IValueConverter {
    public object Convert(object value, Type targetType, object parameter, CultureInfo culture)
        => value is bool b && b ? "⏸" : "▶";
    public object ConvertBack(object value, Type targetType, object parameter, CultureInfo culture)
        => throw new NotSupportedException();
}

[ValueConversion(typeof(double), typeof(string))]
public class ReynoldsConverter : IValueConverter {
    public object Convert(object value, Type targetType, object parameter, CultureInfo culture)
        => value is double d ? $"Re = {d:F0}" : "Re = --";
    public object ConvertBack(object value, Type targetType, object parameter, CultureInfo culture)
        => throw new NotSupportedException();
}

[ValueConversion(typeof(double), typeof(string))]
public class FrameTimeConverter : IValueConverter {
    public object Convert(object value, Type targetType, object parameter, CultureInfo culture)
        => value is double d ? $"{d:F1} ms" : "-- ms";
    public object ConvertBack(object value, Type targetType, object parameter, CultureInfo culture)
        => throw new NotSupportedException();
}

[ValueConversion(typeof(double), typeof(string))]
public class SimTimeConverter : IValueConverter {
    public object Convert(object value, Type targetType, object parameter, CultureInfo culture)
        => value is double d ? $"t = {d:F3} s" : "t = --";
    public object ConvertBack(object value, Type targetType, object parameter, CultureInfo culture)
        => throw new NotSupportedException();
}

}
