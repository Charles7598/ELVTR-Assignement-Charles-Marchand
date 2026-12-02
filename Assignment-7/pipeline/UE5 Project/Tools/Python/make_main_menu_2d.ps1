# The 2D main menu backdrop (designer, 2026-11-30): the "Smoke Throne" concept (top-left of the 3 concepts made by
# ChatGPT), cropped, with its baked-in logo and menu painted over by a dark fade (the game draws the real menu there).
# Input:  Agentic Documentation/images/main-menu-concepts.webp (3 concepts, the first in the top-left quarter).
# Output: SourceArt/UI/MainMenu/T_MainMenu2D.png. Imported by make_main_menu_assets.py.
Add-Type -AssemblyName PresentationCore, WindowsBase, System.Drawing
$repo = Resolve-Path (Join-Path $PSScriptRoot '..\..\..')
$src = Join-Path $repo 'Agentic Documentation\images\main-menu-concepts.webp'
$out = Join-Path $PSScriptRoot '..\..\SourceArt\UI\MainMenu'
New-Item -ItemType Directory -Force $out | Out-Null

# WIC reads WebP (Windows codec); hand the pixels to System.Drawing through a PNG in memory.
$stream = [IO.File]::OpenRead($src)
$frame = [Windows.Media.Imaging.BitmapDecoder]::Create($stream, 'None', 'OnLoad').Frames[0]
$enc = New-Object Windows.Media.Imaging.PngBitmapEncoder
$enc.Frames.Add([Windows.Media.Imaging.BitmapFrame]::Create($frame))
$mem = New-Object IO.MemoryStream
$enc.Save($mem); $stream.Close()
$all = [Drawing.Bitmap]::FromStream($mem)
"source {0}x{1}" -f $all.Width, $all.Height

# The first concept: the top-left panel (its frame stops before the thin separator at about 50% / 50.5%).
$cw = [int]($all.Width * 0.497); $ch = [int]($all.Height * 0.503)
$W = 1920; $H = 1080
$bmp = New-Object Drawing.Bitmap $W, $H
$g = [Drawing.Graphics]::FromImage($bmp)
$g.InterpolationMode = 'HighQualityBicubic'; $g.SmoothingMode = 'AntiAlias'
$g.DrawImage($all, (New-Object Drawing.Rectangle 0, 0, $W, $H), (New-Object Drawing.Rectangle 0, 0, $cw, $ch), 'Pixel')

# Paint the baked logo and menu out: opaque smoke-black over the left 35%, fading out by 46%.
$ink = [Drawing.Color]::FromArgb(255, 9, 12, 13)
$solid = [int]($W * 0.35); $fadeEnd = [int]($W * 0.46)
$g.FillRectangle((New-Object Drawing.SolidBrush $ink), 0, 0, $solid, $H)
$fade = New-Object Drawing.Drawing2D.LinearGradientBrush (New-Object Drawing.Point ($solid - 1), 0), (New-Object Drawing.Point $fadeEnd, 0), $ink, ([Drawing.Color]::FromArgb(0, 9, 12, 13))
$g.FillRectangle($fade, $solid, 0, $fadeEnd - $solid, $H)
$g.Dispose()
$path = Join-Path $out 'T_MainMenu2D.png'
$bmp.Save($path, [Drawing.Imaging.ImageFormat]::Png); $bmp.Dispose(); $all.Dispose()
"wrote $path"
