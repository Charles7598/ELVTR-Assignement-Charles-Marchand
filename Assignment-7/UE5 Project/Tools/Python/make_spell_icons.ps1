# Draws the placeholder spell icons (simple shapes, one per spell, so they read apart on the action bar).
# Output: Art/UI/SpellIcons/T_Icon_<Spell>.png (256 px, transparent: the slot draws its own background).
# Then import them with: run_ue_python.ps1 -Script import_spell_icons.py (editor closed).
# Palette (art-direction.md): the arm's cyan #3FE0D0, a white-hot core, gold #E0B44A for accents.
Add-Type -AssemblyName System.Drawing
$out = Join-Path $PSScriptRoot '..\..\..\Art\UI\SpellIcons'
New-Item -ItemType Directory -Force $out | Out-Null
$N = 256
$Cyan = [Drawing.Color]::FromArgb(255, 0x3F, 0xE0, 0xD0)
$CyanSoft = [Drawing.Color]::FromArgb(110, 0x3F, 0xE0, 0xD0)
$Core = [Drawing.Color]::FromArgb(255, 0xE8, 0xFF, 0xFC)
$Gold = [Drawing.Color]::FromArgb(255, 0xE0, 0xB4, 0x4A)

function New-Canvas { $b = New-Object Drawing.Bitmap $N, $N; $g = [Drawing.Graphics]::FromImage($b); $g.SmoothingMode = 'AntiAlias'; $g.Clear([Drawing.Color]::Transparent); return @($b, $g) }
function Save($b, $g, $name) { $g.Dispose(); $b.Save((Join-Path $out "T_Icon_$name.png"), [Drawing.Imaging.ImageFormat]::Png); $b.Dispose(); "T_Icon_$name.png" }
function Pts($arr) { $p = @(); for ($i = 0; $i -lt $arr.Count; $i += 2) { $p += New-Object Drawing.PointF ([float]$arr[$i]), ([float]$arr[$i + 1]) }; return ,[Drawing.PointF[]]$p }
function Glow($g, $color, $x, $y, $r) { for ($k = 6; $k -ge 1; $k--) { $a = [int](18 * (7 - $k)); $rr = $r + $k * 6; $br = New-Object Drawing.SolidBrush ([Drawing.Color]::FromArgb($a, $color)); $g.FillEllipse($br, $x - $rr, $y - $rr, 2 * $rr, 2 * $rr); $br.Dispose() } }

# Deathbolt: a bolt of dark energy flying up-right, a round head and a tapering trail.
$b, $g = New-Canvas
$trail = New-Object Drawing.SolidBrush $CyanSoft
$g.FillPolygon($trail, (Pts @(40,216, 150,92, 178,120)))
$g.FillPolygon((New-Object Drawing.SolidBrush $Cyan), (Pts @(70,196, 152,102, 166,116)))
Glow $g $Cyan 168 88 30
$g.FillEllipse((New-Object Drawing.SolidBrush $Cyan), 136, 52, 68, 68)
$g.FillEllipse((New-Object Drawing.SolidBrush $Core), 154, 70, 32, 32)
Save $b $g 'Deathbolt'

# Unholy Impale: one heavy spike thrust upward from the ground, gold tip.
$b, $g = New-Canvas
Glow $g $Cyan 128 120 40
$g.FillPolygon((New-Object Drawing.SolidBrush $Cyan), (Pts @(128,20, 166,226, 90,226)))
$g.FillPolygon((New-Object Drawing.SolidBrush $Core), (Pts @(128,46, 142,200, 114,200)))
$g.FillPolygon((New-Object Drawing.SolidBrush $Gold), (Pts @(128,20, 139,78, 117,78)))
$pen = New-Object Drawing.Pen $Cyan, 10; $pen.StartCap = 'Round'; $pen.EndCap = 'Round'
$g.DrawLine($pen, 40, 228, 216, 228)
Save $b $g 'UnholyImpale'

# Raw Nova: a ring bursting outward with rays, seen from above.
$b, $g = New-Canvas
Glow $g $Cyan 128 128 60
$ring = New-Object Drawing.Pen $Cyan, 22
$g.DrawEllipse($ring, 58, 58, 140, 140)
$g.DrawEllipse((New-Object Drawing.Pen $Core, 6), 58, 58, 140, 140)
$ray = New-Object Drawing.Pen $Gold, 9; $ray.StartCap = 'Round'; $ray.EndCap = 'Round'
for ($i = 0; $i -lt 8; $i++) { $t = $i * [Math]::PI / 4 + [Math]::PI / 8; $g.DrawLine($ray, [float](128 + 92 * [Math]::Cos($t)), [float](128 + 92 * [Math]::Sin($t)), [float](128 + 118 * [Math]::Cos($t)), [float](128 + 118 * [Math]::Sin($t))) }
$g.FillEllipse((New-Object Drawing.SolidBrush $CyanSoft), 104, 104, 48, 48)
Save $b $g 'RawNova'

# Splinters: five shards fanned out in a cone from the bottom.
$b, $g = New-Canvas
$cone = New-Object Drawing.SolidBrush ([Drawing.Color]::FromArgb(50, $Cyan))
$g.FillPolygon($cone, (Pts @(128,236, 40,40, 216,40)))
foreach ($a in @(-26, -13, 0, 13, 26)) {
    $t = ($a - 90) * [Math]::PI / 180; $len = if ($a -eq 0) { 196 } else { 168 - [Math]::Abs($a) * 1.2 }
    $tx = 128 + $len * [Math]::Cos($t); $ty = 236 + $len * [Math]::Sin($t)
    $mx = 128 + ($len - 46) * [Math]::Cos($t); $my = 236 + ($len - 46) * [Math]::Sin($t)
    $nx = -[Math]::Sin($t) * 10; $ny = [Math]::Cos($t) * 10
    $g.FillPolygon((New-Object Drawing.SolidBrush $Cyan), (Pts @($tx,$ty, ($mx+$nx),($my+$ny), (128+($len-80)*[Math]::Cos($t)),(236+($len-80)*[Math]::Sin($t)), ($mx-$nx),($my-$ny))))
    $g.FillPolygon((New-Object Drawing.SolidBrush $Core), (Pts @($tx,$ty, ($mx+$nx*0.4),($my+$ny*0.4), ($mx-$nx*0.4),($my-$ny*0.4))))
}
$g.FillEllipse((New-Object Drawing.SolidBrush $Gold), 116, 220, 24, 24)
Save $b $g 'Splinters'

# Grasp: a ghostly clawed hand rising out of a circle on the ground.
$b, $g = New-Canvas
Glow $g $Cyan 128 118 54
$g.DrawEllipse((New-Object Drawing.Pen $Cyan, 12), 30, 190, 196, 48)
$g.FillPolygon((New-Object Drawing.SolidBrush $Cyan), (Pts @(104,214, 152,214, 158,128, 98,128)))
$g.FillPolygon((New-Object Drawing.SolidBrush $Core), (Pts @(120,206, 136,206, 140,136, 116,136)))
$claw = New-Object Drawing.Pen $Cyan, 15; $claw.StartCap = 'Round'; $claw.EndCap = 'Round'; $claw.LineJoin = 'Round'
foreach ($f in @(@(102,132, 62,104, 58,58, 74,40), @(116,124, 96,74, 96,30, 112,14), @(138,124, 150,74, 156,30, 172,18), @(154,132, 192,106, 204,64, 220,50), @(98,160, 58,160, 36,134, 34,110))) { $g.DrawCurve($claw, (Pts $f), 0.5) }
$g.FillEllipse((New-Object Drawing.SolidBrush $Gold), 116, 142, 24, 24)
Save $b $g 'Grasp'

# Raise: a body lying on the ground, and the soldier rising out of it in a column of mist, gold eyes.
$b, $g = New-Canvas
$g.FillPolygon((New-Object Drawing.SolidBrush $CyanSoft), (Pts @(28,214, 228,214, 236,232, 20,232)))
$mist = New-Object Drawing.SolidBrush ([Drawing.Color]::FromArgb(60, $Cyan))
$g.FillPolygon($mist, (Pts @(70,214, 186,214, 160,150, 96,150)))
Glow $g $Cyan 128 96 40
$g.FillEllipse((New-Object Drawing.SolidBrush $Cyan), 106, 30, 44, 48)
$g.FillPolygon((New-Object Drawing.SolidBrush $Cyan), (Pts @(80,92, 176,92, 156,168, 100,168)))
$arm = New-Object Drawing.Pen $Cyan, 15; $arm.StartCap = 'Round'; $arm.EndCap = 'Round'; $arm.LineJoin = 'Round'
$g.DrawLines($arm, (Pts @(86,98, 66,140, 58,176)))
$g.DrawLines($arm, (Pts @(170,98, 190,140, 198,176)))
$leg = New-Object Drawing.Pen ([Drawing.Color]::FromArgb(150, $Cyan)), 16; $leg.StartCap = 'Round'
$g.DrawLine($leg, 114, 166, 108, 206)
$g.DrawLine($leg, 142, 166, 148, 206)
$g.FillPolygon((New-Object Drawing.SolidBrush $Core), (Pts @(114,104, 142,104, 136,156, 120,156)))
$g.FillEllipse((New-Object Drawing.SolidBrush $Gold), 115, 50, 9, 9)
$g.FillEllipse((New-Object Drawing.SolidBrush $Gold), 132, 50, 9, 9)
$up = New-Object Drawing.Pen $Gold, 7; $up.StartCap = 'Round'; $up.EndCap = 'Round'; $up.LineJoin = 'Round'
foreach ($x in @(30, 226)) { $g.DrawLines($up, (Pts @(($x - 13),96, $x,80, ($x + 13),96))); $g.DrawLines($up, (Pts @(($x - 13),124, $x,108, ($x + 13),124))) }
Save $b $g 'Raise'

# Reap: jaws of fangs closing on a soul (the bite that eats the corpse; the gold orb is its last life).
$b, $g = New-Canvas
Glow $g $Cyan 128 128 34
$jaw = New-Object Drawing.Pen $Cyan, 16; $jaw.StartCap = 'Round'; $jaw.EndCap = 'Round'
$g.DrawArc($jaw, 34, 22, 188, 150, 200, 140)
$g.DrawArc($jaw, 34, 84, 188, 150, 20, 140)
$fang = New-Object Drawing.SolidBrush $Cyan
foreach ($x in @(70, 100, 128, 156, 186)) { $l = if ($x -eq 128) { 46 } else { 38 }; $g.FillPolygon($fang, (Pts @(($x - 11),58, ($x + 11),58, $x,(58 + $l)))) }
foreach ($x in @(84, 114, 142, 172)) { $g.FillPolygon($fang, (Pts @(($x - 11),198, ($x + 11),198, $x,(198 - 38)))) }
$g.FillEllipse((New-Object Drawing.SolidBrush $Gold), 110, 110, 36, 36)
$g.FillEllipse((New-Object Drawing.SolidBrush $Core), 120, 120, 16, 16)
Save $b $g 'Reap'

# Swap: two figures trading places, two streaks crossing between them in a white-gold flash.
$b, $g = New-Canvas
$ghost = New-Object Drawing.SolidBrush ([Drawing.Color]::FromArgb(120, $Cyan))
foreach ($p in @(@(52, $Cyan), @(204, $null))) {
    $x = $p[0]; $brush = if ($p[1]) { New-Object Drawing.SolidBrush $p[1] } else { $ghost }
    $g.FillEllipse($brush, ($x - 20), 54, 40, 42)
    $g.FillPolygon($brush, (Pts @(($x - 32),104, ($x + 32),104, ($x + 22),196, ($x - 22),196)))
}
$streak = New-Object Drawing.Pen $Cyan, 12; $streak.StartCap = 'Round'; $streak.EndCap = 'ArrowAnchor'
$g.DrawCurve($streak, (Pts @(78,196, 128,128, 178,72)), 0.4)
$g.DrawCurve($streak, (Pts @(178,196, 128,128, 78,72)), 0.4)
Glow $g $Gold 128 128 16
$g.FillEllipse((New-Object Drawing.SolidBrush $Core), 116, 116, 24, 24)
Save $b $g 'Swap'

# Rot: cyan veins cracking outward from a mark on a dark, withering body.
$b, $g = New-Canvas
$g.FillEllipse((New-Object Drawing.SolidBrush ([Drawing.Color]::FromArgb(255, 0x1A, 0x22, 0x26))), 28, 28, 200, 200)
Glow $g $Cyan 128 128 22
$vein = New-Object Drawing.Pen $Cyan, 9; $vein.StartCap = 'Round'; $vein.EndCap = 'Round'; $vein.LineJoin = 'Round'
$thin = New-Object Drawing.Pen $Cyan, 5; $thin.StartCap = 'Round'; $thin.EndCap = 'Round'; $thin.LineJoin = 'Round'
foreach ($v in @(@(128,128, 96,98, 86,58, 64,40), @(128,128, 166,104, 186,70, 214,60), @(128,128, 158,160, 170,198, 196,214), @(128,128, 92,150, 62,160, 42,190), @(128,128, 124,176, 110,214))) { $g.DrawLines($vein, (Pts $v)) }
foreach ($v in @(@(86,58, 104,40), @(186,70, 176,44), @(170,198, 146,218), @(62,160, 40,140), @(96,98, 64,96))) { $g.DrawLines($thin, (Pts $v)) }
$g.FillEllipse((New-Object Drawing.SolidBrush $Core), 114, 114, 28, 28)
Save $b $g 'Rot'

# Hunger: two arcs of fangs closing on a soldier, his life (gold) flowing out of him.
$b, $g = New-Canvas
Glow $g $Cyan 128 128 26
$soul = New-Object Drawing.SolidBrush ([Drawing.Color]::FromArgb(150, $Cyan))
$g.FillEllipse($soul, 112, 86, 32, 32)
$g.FillPolygon($soul, (Pts @(104,120, 152,120, 146,176, 110,176)))
$jaw = New-Object Drawing.Pen $Cyan, 12; $jaw.StartCap = 'Round'; $jaw.EndCap = 'Round'
$g.DrawArc($jaw, 30, 28, 196, 150, 200, 140)
$g.DrawArc($jaw, 30, 80, 196, 150, 20, 140)
$fang = New-Object Drawing.SolidBrush $Cyan
foreach ($x in @(62, 92, 128, 164, 194)) { $l = if ($x -eq 128) { 34 } else { 26 }; $top = if ($x -eq 128) { 28 } elseif ($x -eq 92 -or $x -eq 164) { 34 } else { 52 }; $g.FillPolygon($fang, (Pts @(($x - 9),$top, ($x + 9),$top, $x,($top + $l)))) }
foreach ($x in @(62, 92, 128, 164, 194)) { $l = if ($x -eq 128) { 34 } else { 26 }; $bot = if ($x -eq 128) { 230 } elseif ($x -eq 92 -or $x -eq 164) { 224 } else { 206 }; $g.FillPolygon($fang, (Pts @(($x - 9),$bot, ($x + 9),$bot, $x,($bot - $l)))) }
$g.FillEllipse((New-Object Drawing.SolidBrush $Gold), 116, 132, 24, 24)
$g.FillEllipse((New-Object Drawing.SolidBrush $Core), 122, 138, 12, 12)
Save $b $g 'Hunger'

# Frenzy: the shout's rings around a blood-red flame of rage (the red of the circle under raging soldiers).
$b, $g = New-Canvas
$Blood = [Drawing.Color]::FromArgb(255, 0xC8, 0x1E, 0x28)
$Ember = [Drawing.Color]::FromArgb(255, 0xFF, 0x7A, 0x5A)
Glow $g $Blood 128 150 30
foreach ($r in @(118, 96)) { $ring = New-Object Drawing.Pen ([Drawing.Color]::FromArgb($(if ($r -eq 118) { 150 } else { 230 }), $Cyan)), 9; $g.DrawArc($ring, 128 - $r, 150 - $r, 2 * $r, 2 * $r, 200, 140); $ring.Dispose() }
$g.FillPolygon((New-Object Drawing.SolidBrush $Blood), (Pts @(128,52, 150,98, 176,82, 172,140, 190,132, 178,196, 128,226, 78,196, 66,132, 84,140, 80,82, 106,98)))
$g.FillPolygon((New-Object Drawing.SolidBrush $Ember), (Pts @(128,104, 144,140, 156,132, 150,184, 128,204, 106,184, 100,132, 112,140)))
$g.FillEllipse((New-Object Drawing.SolidBrush $Core), 116, 160, 24, 30)
Save $b $g 'Frenzy'

# Power of Below: the cyan circle on the ground, power surging up out of it, stones lifted from below.
$b, $g = New-Canvas
Glow $g $Cyan 128 196 40
$ring = New-Object Drawing.Pen $Cyan, 10; $g.DrawEllipse($ring, 26, 168, 204, 60); $ring.Dispose()
$g.FillEllipse((New-Object Drawing.SolidBrush $CyanSoft), 40, 176, 176, 44)
foreach ($x in @(78, 128, 178)) {
    $h = if ($x -eq 128) { 168 } else { 120 }
    $g.FillPolygon((New-Object Drawing.SolidBrush $Cyan), (Pts @(($x - 14),196, ($x + 14),196, $x,(196 - $h))))
    $g.FillPolygon((New-Object Drawing.SolidBrush $Core), (Pts @(($x - 5),190, ($x + 5),190, $x,(196 - $h + 26))))
}
$rock = New-Object Drawing.SolidBrush $Gold
$g.FillPolygon($rock, (Pts @(40,104, 56,92, 64,108, 50,118)))
$g.FillPolygon($rock, (Pts @(204,70, 222,62, 226,82, 208,86)))
$g.FillPolygon($rock, (Pts @(150,40, 162,34, 168,48, 154,52)))
Save $b $g 'PowerOfBelow'
