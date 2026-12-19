Add-Type -AssemblyName PresentationCore,WindowsBase
$sizes=16,20,24,32,40,48,64,96,128,256
$stream=[IO.MemoryStream]::new()
$writer=[IO.BinaryWriter]::new($stream)
$writer.Write([uint16]0)
$writer.Write([uint16]1)
$writer.Write([uint16]$sizes.Count)
$offset=6+16*$sizes.Count
foreach($n in $sizes){
    $drawing=[Windows.Media.DrawingVisual]::new()
    $context=$drawing.RenderOpen()
    $context.PushTransform([Windows.Media.ScaleTransform]::new(($n/64),($n/64)))
    $mint=[Windows.Media.LinearGradientBrush]::new([Windows.Media.ColorConverter]::ConvertFromString('#A8FFE0'),[Windows.Media.ColorConverter]::ConvertFromString('#38C4AA'),70)
    $navy=[Windows.Media.SolidColorBrush]::new([Windows.Media.ColorConverter]::ConvertFromString('#10202D'))
    $context.DrawGeometry($mint,$null,[Windows.Media.Geometry]::Parse('M28,2 Q32,0 36,2 L56,13 Q60,15 60,20 L60,44 Q60,49 56,51 L36,62 Q32,64 28,62 L8,51 Q4,49 4,44 L4,20 Q4,15 8,13 Z'))
    $context.DrawGeometry($navy,$null,[Windows.Media.Geometry]::Parse('M16,20 L26,14 L26,28 L38,28 L38,20 L48,14 L48,44 L38,50 L38,36 L26,36 L26,44 L16,50 Z'))
    $context.Pop()
    $context.Close()
    $bmp=[Windows.Media.Imaging.RenderTargetBitmap]::new($n,$n,96,96,[Windows.Media.PixelFormats]::Pbgra32)
    $bmp.Render($drawing)
    $encoder=[Windows.Media.Imaging.PngBitmapEncoder]::new()
    $encoder.Frames.Add([Windows.Media.Imaging.BitmapFrame]::Create($bmp))
    $png=[IO.MemoryStream]::new()
    $encoder.Save($png)
    $writer.Write([byte]($n%256))
    $writer.Write([byte]($n%256))
    $writer.Write([uint16]0)
    $writer.Write([uint16]1)
    $writer.Write([uint16]32)
    $writer.Write([uint32]$png.Length)
    $writer.Write([uint32]$offset)
    $next=$stream.Position
    $stream.Position=$offset
    $writer.Write($png.ToArray())
    $offset=$stream.Position
    $stream.Position=$next
    if($n -eq 128){[IO.File]::WriteAllBytes("$PSScriptRoot\..\assets\HexDeck-icon.png",$png.ToArray())}
}
[IO.File]::WriteAllBytes("$PSScriptRoot\..\assets\HexDeck.ico",$stream.ToArray())
