# Render the flat geometric MikuDesk studio mark as a multiresolution ICO.
Add-Type -AssemblyName System.Drawing
$ico = [IO.BinaryWriter]::new([IO.File]::Create((Join-Path $PSScriptRoot 'Art\MikuDesk.ico')))
$sizes = 16,20,24,32,40,48,64,96,128,256
$ico.Write([uint16]0); $ico.Write([uint16]1); $ico.Write([uint16]$sizes.Count)
$parts = [Collections.ArrayList]::new()
$start = 6 + 16 * $sizes.Count
foreach ($s in $sizes) {
    $bmp = [Drawing.Bitmap]::new($s, $s, [Drawing.Imaging.PixelFormat]::Format32bppArgb)
    $g = [Drawing.Graphics]::FromImage($bmp)
    $g.SmoothingMode = [Drawing.Drawing2D.SmoothingMode]::AntiAlias
    $g.PixelOffsetMode = [Drawing.Drawing2D.PixelOffsetMode]::HighQuality
    $g.Clear([Drawing.Color]::Transparent)

    $pad = $s * 0.06
    $w = $s - 2 * $pad
    $r = $w * 0.24
    $path = [Drawing.Drawing2D.GraphicsPath]::new()
    $d = $r * 2
    $path.AddArc($pad, $pad, $d, $d, 180, 90)
    $path.AddArc($pad + $w - $d, $pad, $d, $d, 270, 90)
    $path.AddArc($pad + $w - $d, $pad + $w - $d, $d, $d, 0, 90)
    $path.AddArc($pad, $pad + $w - $d, $d, $d, 90, 90)
    $path.CloseFigure()

    $bgBrush = [Drawing.SolidBrush]::new([Drawing.Color]::FromArgb(255, 11, 25, 34))
    $g.FillPath($bgBrush, $path)
    $pen = [Drawing.Pen]::new([Drawing.Color]::FromArgb(40, 255, 255, 255), [Math]::Max(1.0, $s * 0.03))
    $g.DrawPath($pen, $path)

    $turquoise = [Drawing.SolidBrush]::new([Drawing.Color]::FromArgb(255, 40, 215, 204))

    # Same M-shaped ribbon as the Studio mark, inset on the icon tile.
    $points = @( (.5,19), (4,5), (8,5), (12,12), (16,5), (20,5),
                 (23.5,19), (19,19), (17,11), (12,19), (7,11), (5,19) )
    $mark = [Drawing.PointF[]]@(
        foreach ($pt in $points) {
            [Drawing.PointF]::new($s * (.15 + .7 * $pt[0] / 24), $s * (.15 + .7 * $pt[1] / 24))
        }
    )
    $g.FillPolygon($turquoise, $mark)

    $ms = [IO.MemoryStream]::new()
    $bmp.Save($ms, [Drawing.Imaging.ImageFormat]::Png)
    $bytes = $ms.ToArray()
    [void]$parts.Add($bytes)
    $ico.Write([byte]($s % 256)); $ico.Write([byte]($s % 256)); $ico.Write([uint16]0)
    $ico.Write([uint16]1); $ico.Write([uint16]32); $ico.Write([int]$bytes.Length); $ico.Write([int]$start)
    $start += $bytes.Length

    $bgBrush.Dispose(); $pen.Dispose(); $turquoise.Dispose(); $path.Dispose(); $g.Dispose(); $bmp.Dispose(); $ms.Dispose()
}
foreach ($bytes in $parts) { $ico.Write([byte[]]$bytes) }
$ico.Dispose()
Write-Output "Generated Art\MikuDesk.ico"
