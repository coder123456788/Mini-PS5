using LibProsperoPkg;

// Builds the Mini PS5 Store deeplink tile as an installable debug .pkg.
// The tile runs no code: param.json deeplinkUri opens the console
// browser at the store payload UI (http://127.0.0.1:8845/), so no
// etaHEN / app-jailbreak is involved. eboot.bin is intentionally
// 0 bytes, matching other deeplink shortcut packages.
var source = args.Length > 0 ? args[0] : "../";
var output = args.Length > 1 ? args[1]
    : "IV9999-MPST00001_00-MINIPS5STORE0001-A0100-V0100.pkg";
var options = new ProsperoBuildOptions
{
    Mode = ProsperoPackageMode.Application,
    SourceFolder = Path.GetFullPath(source),
    OutputPath = Path.GetFullPath(output),
    ContentId = "IV9999-MPST00001_00-MINIPS5STORE0001",
    Version = "01.00",
    Passcode = new string('0', 32),
    Compress = false,
};
var result = ProsperoPackageBuilder.Build(options, Console.WriteLine);
foreach (var warning in result.Warnings)
    Console.WriteLine($"warning: {warning}");
Console.WriteLine(result.OutputPath);
