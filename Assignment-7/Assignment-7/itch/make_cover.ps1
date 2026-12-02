# itch.io cover (630x500, plus a 1260x1000 copy): the 2D main menu backdrop (the designer's "Smoke Throne" concept,
# T_MainMenu2D.png from make_main_menu_2d.ps1), cropped on the hero, dark fades, the title in Cinzel Bold
# (SIL Open Font License) in the UI gold #C9A24A, the tagline in the arm's cyan #3FE0D0 and gold.
#   powershell -NoProfile -ExecutionPolicy Bypass -File Assignment-7\itch\make_cover.ps1
Add-Type -AssemblyName System.Drawing
$repo = Resolve-Path (Join-Path $PSScriptRoot '..\..')
$src = Join-Path $repo 'UE5 Project\SourceArt\UI\MainMenu\T_MainMenu2D.png'
$fonts = Join-Path $repo 'UE5 Project\Fonts\Cinzel'
$W = 1260; $H = 1000
$img = [System.Drawing.Image]::FromFile($src)
$cropW = [int]($img.Height * $W / $H); $cropX = $img.Width - $cropW
$bmp = New-Object System.Drawing.Bitmap $W, $H
$g = [System.Drawing.Graphics]::FromImage($bmp)
$g.InterpolationMode = 'HighQualityBicubic'; $g.SmoothingMode = 'AntiAlias'; $g.TextRenderingHint = 'AntiAliasGridFit'
$g.DrawImage($img, (New-Object System.Drawing.Rectangle 0, 0, $W, $H), (New-Object System.Drawing.Rectangle $cropX, 0, $cropW, $img.Height), 'Pixel')
$left = New-Object System.Drawing.Drawing2D.LinearGradientBrush (New-Object System.Drawing.Point 0,0), (New-Object System.Drawing.Point 760,0), ([System.Drawing.Color]::FromArgb(215,8,10,12)), ([System.Drawing.Color]::FromArgb(0,8,10,12))
$g.FillRectangle($left, 0, 0, 760, $H)
$bottom = New-Object System.Drawing.Drawing2D.LinearGradientBrush (New-Object System.Drawing.Point 0,($H-320)), (New-Object System.Drawing.Point 0,$H), ([System.Drawing.Color]::FromArgb(0,8,10,12)), ([System.Drawing.Color]::FromArgb(200,8,10,12))
$g.FillRectangle($bottom, 0, ($H-320), $W, 320)
$pfc = New-Object System.Drawing.Text.PrivateFontCollection
$pfc.AddFontFile("$fonts\Cinzel-Bold.ttf"); $pfc.AddFontFile("$fonts\Cinzel-Regular.ttf")
$fam = $pfc.Families[0]
$gold = New-Object System.Drawing.SolidBrush ([System.Drawing.ColorTranslator]::FromHtml('#C9A24A'))
$cyan = New-Object System.Drawing.SolidBrush ([System.Drawing.ColorTranslator]::FromHtml('#3FE0D0'))
$shadow = New-Object System.Drawing.SolidBrush ([System.Drawing.Color]::FromArgb(170,0,0,0))
$title = New-Object System.Drawing.Font $fam, 128, ([System.Drawing.FontStyle]::Bold), 'Pixel'
$tag = New-Object System.Drawing.Font $fam, 40, ([System.Drawing.FontStyle]::Regular), 'Pixel'
foreach ($t in @(@('DARK', 70, 90), @('TOUCH', 70, 225))) { $g.DrawString($t[0], $title, $shadow, $t[1]+5, $t[2]+5); $g.DrawString($t[0], $title, $gold, $t[1], $t[2]) }
$pen = New-Object System.Drawing.Pen ([System.Drawing.ColorTranslator]::FromHtml('#C9A24A')), 3
$g.DrawLine($pen, 78, 392, 520, 392)
$g.DrawString('Raise the dead.', $tag, $shadow, 82, 862); $g.DrawString('Raise the dead.', $tag, $cyan, 78, 858)
$g.DrawString('Lead your army.', $tag, $shadow, 82, 917); $g.DrawString('Lead your army.', $tag, $gold, 78, 913)
$bmp.Save((Join-Path $PSScriptRoot 'cover-1260x1000.png'), [System.Drawing.Imaging.ImageFormat]::Png)
$small = New-Object System.Drawing.Bitmap 630, 500
$gs = [System.Drawing.Graphics]::FromImage($small); $gs.InterpolationMode = 'HighQualityBicubic'; $gs.DrawImage($bmp, 0, 0, 630, 500)
$small.Save((Join-Path $PSScriptRoot 'cover-630x500.png'), [System.Drawing.Imaging.ImageFormat]::Png)
$g.Dispose(); $gs.Dispose(); $img.Dispose()
Write-Output 'cover-630x500.png and cover-1260x1000.png written'
