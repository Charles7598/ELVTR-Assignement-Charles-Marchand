# Draws the placeholder icons of the three group orders (order bar, W2-UI-11 "La Bascule"): Attack, Protect, Move.
# Same style as make_spell_icons.ps1 but in gold (an order, not a spell); the order bar's frame takes the group colour.
# Output: Art/UI/OrderIcons/T_Icon_Order<Name>.png (256 px, transparent).
# Then import them with: run_ue_python.ps1 -Script <full path>\make_order_bar_assets.py (editor closed).
Add-Type -AssemblyName System.Drawing
$out = Join-Path $PSScriptRoot '..\..\..\Art\UI\OrderIcons'
New-Item -ItemType Directory -Force $out | Out-Null
$N = 256
$Gold = [Drawing.Color]::FromArgb(255, 0xE0, 0xB4, 0x4A)
$GoldSoft = [Drawing.Color]::FromArgb(90, 0xE0, 0xB4, 0x4A)
$Core = [Drawing.Color]::FromArgb(255, 0xFF, 0xF4, 0xD6)
$Dark = [Drawing.Color]::FromArgb(255, 0x2A, 0x22, 0x14)

function New-Canvas { $b = New-Object Drawing.Bitmap $N, $N; $g = [Drawing.Graphics]::FromImage($b); $g.SmoothingMode = 'AntiAlias'; $g.Clear([Drawing.Color]::Transparent); return @($b, $g) }
function Save($b, $g, $name) { $g.Dispose(); $b.Save((Join-Path $out "T_Icon_Order$name.png"), [Drawing.Imaging.ImageFormat]::Png); $b.Dispose(); "T_Icon_Order$name.png" }
function Pts($arr) { $p = @(); for ($i = 0; $i -lt $arr.Count; $i += 2) { $p += New-Object Drawing.PointF ([float]$arr[$i]), ([float]$arr[$i + 1]) }; return ,[Drawing.PointF[]]$p }
function Glow($g, $color, $x, $y, $r) { for ($k = 6; $k -ge 1; $k--) { $a = [int](14 * (7 - $k)); $rr = $r + $k * 6; $br = New-Object Drawing.SolidBrush ([Drawing.Color]::FromArgb($a, $color)); $g.FillEllipse($br, $x - $rr, $y - $rr, 2 * $rr, 2 * $rr); $br.Dispose() } }
# A sword along a line: blade from (x1,y1) (tip) to (x2,y2) (hilt), guard across, pommel.
function Sword($g, $x1, $y1, $x2, $y2) {
    $dx = $x2 - $x1; $dy = $y2 - $y1; $len = [Math]::Sqrt($dx * $dx + $dy * $dy); $ux = $dx / $len; $uy = $dy / $len; $nx = -$uy; $ny = $ux
    $g.FillPolygon((New-Object Drawing.SolidBrush $Gold), (Pts @($x1,$y1, ($x2 + $nx*13),($y2 + $ny*13), ($x2 - $nx*13),($y2 - $ny*13))))
    $g.FillPolygon((New-Object Drawing.SolidBrush $Core), (Pts @(($x1 + $ux*16),($y1 + $uy*16), ($x2 + $nx*4),($y2 + $ny*4), ($x2 - $nx*4),($y2 - $ny*4))))
    $guard = New-Object Drawing.Pen $Gold, 14; $guard.StartCap = 'Round'; $guard.EndCap = 'Round'
    $g.DrawLine($guard, [float]($x2 + $nx*34), [float]($y2 + $ny*34), [float]($x2 - $nx*34), [float]($y2 - $ny*34))
    $grip = New-Object Drawing.Pen $Gold, 11; $grip.EndCap = 'Round'
    $g.DrawLine($grip, [float]$x2, [float]$y2, [float]($x2 + $ux*34), [float]($y2 + $uy*34))
    $g.FillEllipse((New-Object Drawing.SolidBrush $Gold), [float]($x2 + $ux*40 - 11), [float]($y2 + $uy*40 - 11), 22, 22)
}

# Attack: two swords crossed, tips up.
$b, $g = New-Canvas
Glow $g $Gold 128 112 46
Sword $g 44 40 172 168
Sword $g 212 40 84 168
Save $b $g 'Attack'

# Protect: a shield with the master's mark (a small figure) inside.
$b, $g = New-Canvas
Glow $g $Gold 128 128 56
$shield = Pts @(128,26, 214,58, 208,140, 128,232, 48,140, 42,58)
$g.FillPolygon((New-Object Drawing.SolidBrush $Gold), $shield)
$inner = Pts @(128,48, 194,72, 189,136, 128,206, 67,136, 62,72)
$g.FillPolygon((New-Object Drawing.SolidBrush $Dark), $inner)
$g.FillEllipse((New-Object Drawing.SolidBrush $Core), 112, 84, 32, 32)
$g.FillPolygon((New-Object Drawing.SolidBrush $Core), (Pts @(128,112, 156,170, 100,170)))
Save $b $g 'Protect'

# Move: a banner planted on the ground, a ring where the soldiers gather.
$b, $g = New-Canvas
$ring = New-Object Drawing.Pen $GoldSoft, 10
$g.DrawEllipse($ring, 46, 186, 164, 50)
$g.DrawEllipse((New-Object Drawing.Pen $Gold, 4), 46, 186, 164, 50)
$pole = New-Object Drawing.Pen $Gold, 12; $pole.StartCap = 'Round'; $pole.EndCap = 'Round'
$g.DrawLine($pole, 92, 30, 92, 212)
Glow $g $Gold 146 76 28
$g.FillPolygon((New-Object Drawing.SolidBrush $Gold), (Pts @(98,32, 214,58, 172,82, 214,108, 98,130)))
$g.FillPolygon((New-Object Drawing.SolidBrush $Core), (Pts @(106,50, 176,64, 150,80, 106,92)))
Save $b $g 'Move'
