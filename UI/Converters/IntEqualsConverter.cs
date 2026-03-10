using System;
using System.Globalization;
using System.Windows.Data;

namespace WindtunnelUI.Converters {

/// <summary>
/// Returns true when the bound integer equals the converter parameter.
/// Used for radio-button-style tab / field selection.
/// Usage: Converter={StaticResource IntEquals}, ConverterParameter=2
/// </summary>
[ValueConversion(typeof(int), typeof(bool))]
public class IntEqualsConverter : IValueConverter {
    public object Convert(object value, Type targetType, object parameter, CultureInfo culture) {
        if (value is int i && parameter is string s && int.TryParse(s, out int p))
            return i == p;
        return false;
    }

    public object ConvertBack(object value, Type targetType, object parameter, CultureInfo culture) {
        if (value is bool b && b && parameter is string s && int.TryParse(s, out int p))
            return p;
        return Binding.DoNothing;
    }
}

}
