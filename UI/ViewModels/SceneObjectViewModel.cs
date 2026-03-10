namespace WindtunnelUI.ViewModels {

public class SceneObjectViewModel : ViewModelBase {
    private uint   _id;
    private string _name   = string.Empty;
    private bool   _selected;

    public uint   Id       { get => _id;       set => SetField(ref _id,       value); }
    public string Name     { get => _name;     set => SetField(ref _name,     value); }
    public bool   Selected { get => _selected; set => SetField(ref _selected, value); }

    public SceneObjectViewModel(uint id, string name) {
        _id   = id;
        _name = name;
    }
}

}
