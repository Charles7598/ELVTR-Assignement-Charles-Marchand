# Draws the ring patterns of the army order markers (designer, 2026-11-19, W2-UI-12, from the concept): white on
# black, 512 px, the ring filling the square (the decal is as wide as the marker). The material tints them.
# Output: SourceArt/VFX/OrderMarkers/T_OrderRing_<Name>.png. Imported by make_order_marker_assets.py.
Add-Type -AssemblyName System.Drawing
$out = Join-Path $PSScriptRoot '..\..\SourceArt\VFX\OrderMarkers'
New-Item -ItemType Directory -Force $out | Out-Null
$N = 512; $C = $N / 2
$K = 2.0   # line thickness factor (readable from the third-person camera)

function New-Canvas { $b = New-Object Drawing.Bitmap $N, $N; $g = [Drawing.Graphics]::FromImage($b); $g.SmoothingMode = 'AntiAlias'; $g.Clear([Drawing.Color]::Black); return @($b, $g) }
function Save($b, $g, $name) { $g.Dispose(); $b.Save((Join-Path $out "T_OrderRing_$name.png"), [Drawing.Imaging.ImageFormat]::Png); $b.Dispose(); "T_OrderRing_$name.png" }
function Gray($v) { [Drawing.Color]::FromArgb(255, $v, $v, $v) }
function SoftPen($v, $w) { $p = New-Object Drawing.Pen (Gray $v), ($w * $K); $p.StartCap = 'Round'; $p.EndCap = 'Round'; $p }
# A ring of radius r (0-1 of the half size), with a soft glow under a bright line.
function Ring($g, $r, $w, $v) {
  $rr = $r * $C
  foreach ($k in @(3, 2)) { $g.DrawEllipse((SoftPen ([int]($v * 0.18 * (4 - $k))) ($w * $k * 2)), $C - $rr, $C - $rr, 2 * $rr, 2 * $rr) }
  $g.DrawEllipse((SoftPen $v $w), $C - $rr, $C - $rr, 2 * $rr, 2 * $rr)
}
function Arc($g, $r, $w, $v, $start, $sweep) {
  $rr = $r * $C
  $g.DrawArc((SoftPen ([int]($v * 0.3)) ($w * 4)), $C - $rr, $C - $rr, 2 * $rr, 2 * $rr, $start, $sweep)
  $g.DrawArc((SoftPen $v $w), $C - $rr, $C - $rr, 2 * $rr, 2 * $rr, $start, $sweep)
}
function P($r, $deg) { $a = $deg * [Math]::PI / 180; New-Object Drawing.PointF ([float]($C + [Math]::Cos($a) * $r * $C)), ([float]($C + [Math]::Sin($a) * $r * $C)) }
function Poly($g, $pts, $v) { $g.FillPolygon((New-Object Drawing.SolidBrush (Gray $v)), [Drawing.PointF[]]$pts) }
# A diamond centred at radius r, angle deg: long along the radius.
function Diamond($g, $r, $deg, $len, $wid, $v) { Poly $g @((P ($r + $len) $deg), (P $r ($deg + $wid)), (P ($r - $len) $deg), (P $r ($deg - $wid))) $v }
# A chevron at radius r pointing inward.
function Chevron($g, $r, $deg, $size, $v) {
  $pen = SoftPen $v ($size * 0.28)
  $g.DrawLines($pen, [Drawing.PointF[]]@((P ($r + $size / $C) ($deg - 9)), (P $r $deg), (P ($r + $size / $C) ($deg + 9))))
}

# Aim: a ring with three chevrons pointing in, rune ticks, a dashed inner ring, a small diamond in the middle.
$b, $g = New-Canvas
Ring $g 0.80 7 255
for ($a = 0; $a -lt 360; $a += 20) { Arc $g 0.62 3 150 $a 10 }
foreach ($a in @(270, 30, 150)) { Chevron $g 0.62 $a 70 255 }
foreach ($a in @(90, 210, 330)) { Diamond $g 0.80 $a 0.07 3 255 }
Diamond $g 0 0 0.06 90 220
Save $b $g 'Aim'

# Move: a double ring with rune ticks between, four diamond points out at the cardinal directions, a faint core.
$b, $g = New-Canvas
Ring $g 0.84 6 255
Ring $g 0.70 3 190
for ($a = 0; $a -lt 360; $a += 12) { if ($a % 90 -ne 0) { $g.DrawLine((SoftPen 170 3), (P 0.73 $a), (P 0.81 $a)) } }
foreach ($a in @(0, 90, 180, 270)) { Diamond $g 0.86 $a 0.12 5 255 }
Ring $g 0.38 2 110
foreach ($a in @(45, 135, 225, 315)) { Diamond $g 0.55 $a 0.05 4 160 }
Save $b $g 'Move'

# Attack: a sharp ring with spikes pointing in and small barbs out, an inner ring.
$b, $g = New-Canvas
Ring $g 0.78 6 255
for ($a = 0; $a -lt 360; $a += 45) { Poly $g @((P 0.78 ($a - 6)), (P 0.56 $a), (P 0.78 ($a + 6))) 230; Poly $g @((P 0.78 ($a + 22 - 3)), (P 0.90 ($a + 22)), (P 0.78 ($a + 22 + 3))) 200 }
Ring $g 0.50 3 170
Save $b $g 'Attack'

# Protect: a ring of runes around a shield outline.
$b, $g = New-Canvas
Ring $g 0.88 5 255
for ($a = 0; $a -lt 360; $a += 10) { $g.DrawLine((SoftPen 150 3), (P 0.80 $a), (P 0.84 $a)) }
Ring $g 0.76 2 140
$shield = New-Object Drawing.Drawing2D.GraphicsPath
$shield.AddLines([Drawing.PointF[]]@((New-Object Drawing.PointF ($C - 95), ($C - 110)), (New-Object Drawing.PointF $C, ($C - 135)), (New-Object Drawing.PointF ($C + 95), ($C - 110))))
$shield.AddBezier((New-Object Drawing.PointF ($C + 95), ($C - 110)), (New-Object Drawing.PointF ($C + 95), ($C + 20)), (New-Object Drawing.PointF ($C + 50), ($C + 90)), (New-Object Drawing.PointF $C, ($C + 135)))
$shield.AddBezier((New-Object Drawing.PointF $C, ($C + 135)), (New-Object Drawing.PointF ($C - 50), ($C + 90)), (New-Object Drawing.PointF ($C - 95), ($C + 20)), (New-Object Drawing.PointF ($C - 95), ($C - 110)))
$g.DrawPath((SoftPen 70 26), $shield)
$g.DrawPath((SoftPen 240 7), $shield)
Save $b $g 'Protect'

# Corpse: a broken ring of thorns, hooks bent along it, four big spikes on the diagonals.
$b, $g = New-Canvas
for ($a = 0; $a -lt 360; $a += 45) { Arc $g 0.72 7 255 ($a + 6) 33 }
for ($a = 0; $a -lt 360; $a += 15) { if ($a % 45 -ne 0) { Poly $g @((P 0.72 ($a - 3)), (P 0.86 ($a + 4)), (P 0.72 ($a + 2))) 220; Poly $g @((P 0.72 ($a - 2)), (P 0.62 ($a - 6)), (P 0.72 ($a + 3))) 170 } }
foreach ($a in @(45, 135, 225, 315)) { Diamond $g 0.80 $a 0.18 4 255 }
Ring $g 0.50 2 90
Save $b $g 'Corpse'
