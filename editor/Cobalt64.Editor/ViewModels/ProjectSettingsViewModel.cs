using Cobalt64.Editor.Models.Settings;
using CommunityToolkit.Mvvm.ComponentModel;

namespace Cobalt64.Editor.ViewModels;

public partial class ProjectSettingsViewModel : ViewModelBase
{
    [ObservableProperty] public partial ProjectSettings ProjectSettings { get; set; } = new ProjectSettings();
}
