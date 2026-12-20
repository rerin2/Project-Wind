# 이 파일은 무엇을 하나요?
# 동굴 자료(19a)를 "그림판처럼" 자동으로 그려 주는 스크립트예요. 모두 직접 그린 도형이라 저작권 걱정이 없어요.
#
# 사용법 (저장소 맨 위 폴더에서):  powershell -NoProfile -File tools\test_content\generate_cave_content.ps1
# 만들어지는 파일:
#   content/monsters/crystal_beetle.bmp  수정 갑옷벌레 (64x32: 보통 / 돌진 예고, 칸 32x32)
#   content/monsters/crystal_queen.bmp   수정 여왕 갑옷벌레, 보스 (128x64: 보통 / 공격 예고, 칸 64x64, 19b)
#   content/maps/cave.json               가로 44칸 x 세로 30칸 수정 동굴 (왼쪽 끝 입구가 숲으로 이어져요)
# 동굴 타일(22 바닥, 23 벽, 24 수정)은 generate_test_content.ps1이 test_tiles.bmp에 그려요.
# 몬스터 설명(monsters/crystal_beetle.json, crystal_queen.json)과 공격(attacks/*.json)은 사람이 직접 고치는 파일이라 만들지 않아요.
# 이미 있는 cave.json은 덮어쓰지 않아요(손으로 고친 배치 지키기). 처음 모양으로 되돌리려면 -OverwriteMaps를 붙여요.
# 분홍색(255,0,255)은 "투명"이라는 약속이에요.

param([switch]$OverwriteMaps)  # 붙이면 이미 있는 맵도 처음 모양으로 덮어써요

$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing

$root = Resolve-Path (Join-Path $PSScriptRoot '..\..')
$content = Join-Path $root 'content'
$transparent = [System.Drawing.Color]::FromArgb(255, 0, 255)

# 새 도화지 (그림, 붓). 처음엔 전체가 투명색이에요.
function New-Canvas([int]$width, [int]$height) {
    $bmp = New-Object System.Drawing.Bitmap($width, $height, [System.Drawing.Imaging.PixelFormat]::Format24bppRgb)
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::None
    $g.PixelOffsetMode = [System.Drawing.Drawing2D.PixelOffsetMode]::Half
    $g.Clear($transparent)
    return @($bmp, $g)
}

# 빨강·초록·파랑(0~255)을 섞은 물감
function Brush([int]$r, [int]$gr, [int]$b) {
    return New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb($r, $gr, $b))
}

# BMP로 저장해요. 폴더가 없으면 먼저 만들어요.
function Save-Bmp($bmp, [string]$path) {
    New-Item -ItemType Directory -Force (Split-Path $path) | Out-Null
    $bmp.Save($path, [System.Drawing.Imaging.ImageFormat]::Bmp)
    Write-Host "wrote $path"
}

# 맵 파일 저장: UTF-8(BOM 없음), 줄바꿈 LF. 이미 있으면 -OverwriteMaps 없이는 건드리지 않아요.
function Save-Map([string]$path, [string]$text) {
    if ((Test-Path $path) -and -not $OverwriteMaps) {
        Write-Host "kept  $path (use -OverwriteMaps to replace it)"
        return
    }
    New-Item -ItemType Directory -Force (Split-Path $path) | Out-Null
    [System.IO.File]::WriteAllText($path, ($text -replace "`r`n", "`n") + "`n", (New-Object System.Text.UTF8Encoding($false)))
    Write-Host "wrote $path"
}

# 네모·동그라미·다각형 (지금 붓 $g, 기준점 $ox $oy에서 떨어진 자리에 칠해요)
function Box($brush, [int]$x, [int]$y, [int]$w, [int]$h) { $g.FillRectangle($brush, $ox + $x, $oy + $y, $w, $h) }
function Oval($brush, [int]$x, [int]$y, [int]$w, [int]$h) { $g.FillEllipse($brush, $ox + $x, $oy + $y, $w, $h) }
function Poly($brush, [int[]]$xy) {
    $points = New-Object 'System.Drawing.Point[]' ($xy.Count / 2)
    for ($i = 0; $i -lt $points.Count; $i++) {
        $points[$i] = New-Object System.Drawing.Point(($ox + $xy[2 * $i]), ($oy + $xy[2 * $i + 1]))
    }
    $g.FillPolygon($brush, $points)
}

# ------------------------------------------------------ 수정 갑옷벌레 (19a) ----
# 그림 판 (64x32, 칸 32x32): 0 = 보통, 1 = 돌진 예고(몸을 낮추고 등 수정이 하얗게 달아오름, 눈이 빨개짐).
# 앞에서 본 모습이라 좌우가 같아요. 발 위치는 칸의 (16, 28): monsters/crystal_beetle.json의 "origin"과 같아요.
$canvas = New-Canvas 64 32
$bmp = $canvas[0]; $g = $canvas[1]
$btInk = Brush 22 18 36; $btShell = Brush 70 62 108; $btShellLight = Brush 98 90 140; $btShellShine = Brush 136 128 178
$btHead = Brush 48 42 74; $btLeg = Brush 34 28 52
$btCrystal = Brush 95 163 208; $btCrystalLight = Brush 168 220 239; $btCore = Brush 242 246 247

# 등에 솟은 수정 하나 (x: 가운데, top: 꼭대기, base: 밑동 높이, hot: 예고 때 하얗게 달아오름)
function Draw-BackCrystal([int]$x, [int]$top, [int]$base, [bool]$hot) {
    Poly $btInk @(($x - 3), $base, ($x - 3), ($top + 2), $x, ($top - 1), ($x + 3), ($top + 2), ($x + 3), $base)   # 테두리
    Poly $btCrystal @(($x - 2), $base, ($x - 2), ($top + 2), $x, $top, ($x + 2), ($top + 2), ($x + 2), $base)     # 몸
    Poly $btCrystalLight @(($x - 2), $base, ($x - 2), ($top + 2), $x, $top, $x, $base)                             # 밝은 면
    if ($hot) { Box $btCore ($x - 1) ($top + 2) 2 ($base - $top - 3) }                                              # 달아오른 심
    else { Box $btCore ($x - 1) ($top + 3) 1 2 }                                                                    # 작은 반짝임
}

# 벌레 하나 (ox: 칸 왼쪽, angry: 돌진 예고)
function Draw-Beetle([int]$cellX, [bool]$angry) {
    $script:ox = $cellX; $script:oy = 0
    $drop = if ($angry) { 2 } else { 0 }                     # 예고 때 몸을 2픽셀 낮춰요
    # 다리 세 쌍: 몸 옆에서 바닥(28줄)으로. 예고 때는 더 벌려요
    $spread = if ($angry) { 2 } else { 0 }
    foreach ($leg in @(@(6, 18), @(5, 22), @(7, 25))) {
        Box $btLeg ($leg[0] - $spread) ($leg[1] + $drop) 3 1;  Box $btLeg ($leg[0] - $spread - 1) ($leg[1] + $drop) 1 (28 - $leg[1] - $drop)
        Box $btLeg (32 - $leg[0] - 3 + $spread) ($leg[1] + $drop) 3 1; Box $btLeg (32 - $leg[0] + $spread) ($leg[1] + $drop) 1 (28 - $leg[1] - $drop)
    }
    # 등 수정 세 개 (껍데기 뒤에서 솟아요)
    Draw-BackCrystal 10 (6 + $drop) (14 + $drop) $angry
    Draw-BackCrystal 22 (7 + $drop) (14 + $drop) $angry
    Draw-BackCrystal 16 (1 + $drop) (12 + $drop) $angry
    # 둥근 껍데기
    Oval $btInk 4 (10 + $drop) 24 17
    Oval $btShell 5 (11 + $drop) 22 15
    Oval $btShellLight 7 (12 + $drop) 18 7                    # 위쪽 밝은 면
    Box $btShellShine 10 (13 + $drop) 4 1                      # 가장 밝은 줄
    Box $btInk 16 (11 + $drop) 1 12                            # 껍데기 가운데 이음선
    # 머리 (앞쪽 아래)
    Oval $btInk 10 (19 + $drop) 12 9
    Oval $btHead 11 (20 + $drop) 10 7
    $eye = if ($angry) { Brush 232 80 80 } else { Brush 242 181 68 }   # 보통은 금빛, 예고 때 빨강
    Box $eye 13 (22 + $drop) 2 1; Box $eye 18 (22 + $drop) 2 1
    # 큰턱: 예고 때 바깥으로 벌어져요
    $jaw = if ($angry) { 2 } else { 0 }
    Box $btInk (12 - $jaw) (26 + $drop - $jaw) 2 2; Box $btInk (18 + $jaw) (26 + $drop - $jaw) 2 2
    if ($angry) { Box (Brush 244 236 220) (12 - $jaw) (25 + $drop - $jaw) 1 1; Box (Brush 244 236 220) (19 + $jaw) (25 + $drop - $jaw) 1 1 }
}
Draw-Beetle 0 $false
Draw-Beetle 32 $true
Save-Bmp $bmp (Join-Path $content 'monsters\crystal_beetle.bmp')
$g.Dispose(); $bmp.Dispose()

# ------------------------------------------------- 수정 여왕 갑옷벌레 (19b) ----
# 그림 판 (128x64, 칸 64x64): 0 = 보통, 1 = 공격 예고(몸을 낮추고 왕관 수정이 하얗게 달아오름, 눈이 빨개짐).
# 벌레보다 두 배 크고, 등에 수정 왕관(다섯 개)과 가운데 보랏빛 보석이 있어요. 좌우가 같아요.
# 발 위치는 칸의 (32, 58): monsters/crystal_queen.json의 "origin"과 같아요.
$canvas = New-Canvas 128 64
$bmp = $canvas[0]; $g = $canvas[1]
$qnShell = Brush 58 46 96; $qnShellLight = Brush 92 78 140; $qnShellShine = Brush 140 128 190
$qnHead = Brush 42 34 70; $qnGem = Brush 176 96 208; $qnGemLight = Brush 228 168 244

# 왕관 수정 하나 (x: 가운데, top: 꼭대기, base: 밑동, half: 반폭, hot: 예고 때 달아오름)
function Draw-CrownCrystal([int]$x, [int]$top, [int]$base, [int]$half, [bool]$hot) {
    Poly $btInk @(($x - $half - 1), $base, ($x - $half - 1), ($top + 3), $x, ($top - 1), ($x + $half + 1), ($top + 3), ($x + $half + 1), $base)
    Poly $btCrystal @(($x - $half), $base, ($x - $half), ($top + 3), $x, $top, ($x + $half), ($top + 3), ($x + $half), $base)
    Poly $btCrystalLight @(($x - $half), $base, ($x - $half), ($top + 3), $x, $top, $x, $base)        # 밝은 면
    if ($hot) { Box $btCore ($x - 1) ($top + 3) 2 ($base - $top - 5) }                                 # 달아오른 심
    else { Box $btCore ($x - 1) ($top + 4) 1 3 }                                                       # 작은 반짝임
}

# 여왕 하나 (cellX: 칸 왼쪽, angry: 공격 예고)
function Draw-Queen([int]$cellX, [bool]$angry) {
    $script:ox = $cellX; $script:oy = 0
    $drop = if ($angry) { 3 } else { 0 }                   # 예고 때 몸을 3픽셀 낮춰요
    $spread = if ($angry) { 3 } else { 0 }                 # 다리를 더 벌려요
    # 다리 세 쌍 (두 마디: 옆으로 뻗고 바닥 58줄까지 내려와요)
    foreach ($leg in @(@(10, 34), @(7, 41), @(10, 48))) {
        Box $btLeg ($leg[0] - $spread) ($leg[1] + $drop) 6 2
        Box $btLeg ($leg[0] - $spread - 2) ($leg[1] + $drop) 2 (58 - $leg[1] - $drop)
        Box $btLeg (64 - $leg[0] - 6 + $spread) ($leg[1] + $drop) 6 2
        Box $btLeg (64 - $leg[0] + $spread) ($leg[1] + $drop) 2 (58 - $leg[1] - $drop)
    }
    # 왕관 수정 다섯 개 (껍데기 뒤에서 솟아요, 가운데가 가장 높아요)
    Draw-CrownCrystal 14 (16 + $drop) (28 + $drop) 3 $angry
    Draw-CrownCrystal 50 (16 + $drop) (28 + $drop) 3 $angry
    Draw-CrownCrystal 22 (8 + $drop) (26 + $drop) 4 $angry
    Draw-CrownCrystal 42 (8 + $drop) (26 + $drop) 4 $angry
    Draw-CrownCrystal 32 (2 + $drop) (24 + $drop) 5 $angry
    # 큰 둥근 껍데기
    Oval $btInk 6 (20 + $drop) 52 34
    Oval $qnShell 8 (22 + $drop) 48 30
    Oval $qnShellLight 12 (24 + $drop) 40 13                # 위쪽 밝은 면
    Box $qnShellShine 18 (26 + $drop) 9 2                   # 가장 밝은 줄
    Box $btInk 31 (22 + $drop) 2 24                         # 껍데기 가운데 이음선
    # 가운데 보석 (여왕 표시): 예고 때 더 밝게
    $gem = if ($angry) { $qnGemLight } else { $qnGem }
    Oval $btInk 27 (27 + $drop) 10 9
    Oval $gem 28 (28 + $drop) 8 7
    Box $btCore 30 (29 + $drop) 2 2
    # 머리 (앞쪽 아래)
    Oval $btInk 20 (40 + $drop) 24 17
    Oval $qnHead 22 (42 + $drop) 20 13
    $eye = if ($angry) { Brush 236 72 72 } else { Brush 242 181 68 }   # 보통은 금빛, 예고 때 빨강
    Box $eye 25 (46 + $drop) 4 2; Box $eye 35 (46 + $drop) 4 2
    # 큰턱: 예고 때 바깥으로 벌어지고 끝이 하얘요
    $jaw = if ($angry) { 3 } else { 0 }
    Box $btInk (23 - $jaw) (53 + $drop - $jaw) 4 4; Box $btInk (37 + $jaw) (53 + $drop - $jaw) 4 4
    if ($angry) { $tip = Brush 244 236 220; Box $tip (23 - $jaw) (52 + $drop - $jaw) 2 2; Box $tip (39 + $jaw) (52 + $drop - $jaw) 2 2 }
}
Draw-Queen 0 $false
Draw-Queen 64 $true
Save-Bmp $bmp (Join-Path $content 'monsters\crystal_queen.bmp')
$g.Dispose(); $bmp.Dispose()

# --------------------------------------------------------------- 수정 동굴 ----
# 가로 44칸 x 세로 30칸. 처음엔 전부 동굴 벽(23)이고, 방과 굴을 파서 바닥(22)을 만들어요.
# 길: 입구 굴 A → 큰 굴 B → (위로) 수정 회랑 C → (아래로) 쿠션 방 D → 보스 문 → 보스 방 E
#     B 아래로는 연못 굴 F(막다른 옆길)가 있어요. 보스 방 E에는 수정 여왕(19b)이 있고,
#     보스 문(30, 13~15)에는 안개 문 세 칸이 있어 싸우는 동안 닫혀요.
$W = 44; $H = 30
$floor = 22; $wall = 23; $water = 4; $entrance = 12; $rock = 8; $torch = 11; $crystal = 24
$ground = New-Object 'int[]' ($W * $H)
$objects = New-Object 'int[]' ($W * $H)
$rng = New-Object System.Random 1919

function Idx([int]$x, [int]$y) { return $y * $W + $x }
for ($i = 0; $i -lt $ground.Count; $i++) { $ground[$i] = $wall }

# (x1, y1)~(x2, y2) 네모 안을 모두 바닥으로 파요
function Carve([int]$x1, [int]$y1, [int]$x2, [int]$y2) {
    for ($y = $y1; $y -le $y2; $y++) { for ($x = $x1; $x -le $x2; $x++) { $ground[(Idx $x $y)] = $floor } }
}

# 방: 이름, x1, y1, x2, y2
$rooms = @(
    @('A', 1, 11, 7, 17),     # 입구 굴
    @('B', 12, 8, 21, 20),    # 큰 굴 (박쥐·벌레, 작은 연못)
    @('C', 10, 1, 28, 5),     # 수정 회랑 (길고 낮은 굴)
    @('D', 23, 11, 29, 17),   # 쿠션 방 (보스 방 앞 쉼터)
    @('E', 31, 8, 42, 21),    # 보스 방 (12x14, 19b에서 보스가 들어와요)
    @('F', 12, 23, 28, 27)    # 연못 굴 (막다른 옆길)
)
foreach ($r in $rooms) { Carve $r[1] $r[2] $r[3] $r[4] }

# 방 가장자리를 들쭉날쭉하게: 가장자리 칸의 28%를 다시 벽으로 (안쪽으로만 깎아서 다른 방과 이어지지 않아요)
# 보스 방은 싸움터라 깎지 않아요.
foreach ($r in $rooms) {
    if ($r[0] -eq 'E') { continue }
    for ($y = $r[2]; $y -le $r[4]; $y++) {
        for ($x = $r[1]; $x -le $r[3]; $x++) {
            $edge = ($x -eq $r[1]) -or ($x -eq $r[3]) -or ($y -eq $r[2]) -or ($y -eq $r[4])
            if ($edge -and $rng.NextDouble() -lt 0.28) { $ground[(Idx $x $y)] = $wall }
        }
    }
}
# 보스 방은 네 모서리만 둥글게 깎아요
foreach ($c in @(@(31, 8), @(42, 8), @(31, 21), @(42, 21))) { $ground[(Idx $c[0] $c[1])] = $wall }

# 굴(방 사이 길): 방 안쪽까지 한 칸씩 더 파서, 깎인 가장자리 때문에 막히지 않게 해요
Carve 1 13 3 15       # 입구 앞 (출구 칸 옆이 늘 열려 있게)
Carve 7 13 13 15      # A → B
Carve 15 4 17 9       # B → C (위로)
Carve 24 4 26 12      # C → D (아래로)
Carve 29 13 31 15     # D → E (보스 문, 3칸 높이 1칸 길이)
Carve 17 19 19 24     # B → F (아래로)

# 왼쪽 벽 출구 (0, 14): 밟으면 숲의 동굴 입구 앞으로 돌아가요
$ground[(Idx 0 14)] = $entrance

# 연못 두 개
for ($y = 16; $y -le 18; $y++) { for ($x = 14; $x -le 16; $x++) { $ground[(Idx $x $y)] = $water } }
for ($y = 24; $y -le 25; $y++) { for ($x = 21; $x -le 24; $x++) { $ground[(Idx $x $y)] = $water } }   # 아래 26줄은 지나가는 길

# 바위 (낮은 물건, 못 지나감)
foreach ($r in @(@(6, 12), @(21, 19), @(13, 19), @(17, 1), @(28, 5), @(13, 27), @(22, 23))) { $objects[(Idx $r[0] $r[1])] = $rock }
# 횃불: 입구 둘, 큰 굴 둘, 쉼터 둘, 보스 문 양옆 둘(벽에 걸린 횃불), 보스 방 네 모서리
$torches = @(@(2, 12), @(6, 16), @(12, 11), @(21, 15), @(23, 11), @(29, 11), @(30, 12), @(30, 16),
             @(32, 9), @(41, 9), @(32, 20), @(41, 20))
foreach ($t in $torches) { $objects[(Idx $t[0] $t[1])] = $torch }
# 빛나는 수정: 회랑 다섯, 연못 굴 셋
$crystals = @(@(11, 1), @(14, 5), @(20, 1), @(22, 5), @(28, 1), @(12, 23), @(17, 27), @(28, 27))
foreach ($c in $crystals) { $objects[(Idx $c[0] $c[1])] = $crystal }

# 몬스터와 쿠션 자리 (id, x, y, 파일)
$monsters = @(
    @('cave_bat_1', 14, 10, 'monsters/bat.json'),
    @('cave_bat_2', 20, 11, 'monsters/bat.json'),
    @('cave_beetle_1', 17, 13, 'monsters/crystal_beetle.json'),
    @('cave_beetle_2', 19, 17, 'monsters/crystal_beetle.json'),
    @('cave_beetle_3', 13, 3, 'monsters/crystal_beetle.json'),
    @('cave_mushroom_1', 19, 3, 'monsters/mushroom.json'),
    @('cave_bat_3', 23, 3, 'monsters/bat.json'),
    @('cave_beetle_4', 27, 3, 'monsters/crystal_beetle.json'),
    @('cave_beetle_5', 15, 25, 'monsters/crystal_beetle.json'),
    @('cave_bat_4', 19, 26, 'monsters/bat.json'),
    @('cave_mushroom_2', 27, 24, 'monsters/mushroom.json'),
    @('cave_beetle_6', 27, 26, 'monsters/crystal_beetle.json')
)
$cushion = @(24, 16)
$queen = @('cave_queen', 37, 14)                         # 보스: 보스 방 가운데쯤 (19b)
$gates = @(@(30, 13), @(30, 14), @(30, 15))              # 안개 문 칸 (보스 문 복도, 양옆 횃불 사이)
$spawnForest = @(2, 14)
$spawnDefault = @(3, 14)

# 이 칸을 걸을 수 있나요? (바닥이고 위에 물건이 없음)
function Is-Open([int]$x, [int]$y) {
    $i = Idx $x $y
    return (($ground[$i] -eq $floor) -or ($ground[$i] -eq $entrance)) -and ($objects[$i] -eq 0)
}

# 입구에서 걸어갈 수 있는 칸을 모두 찾아요 (너비 우선 탐색: 가까운 칸부터 차례로 퍼져 나가요)
$reach = New-Object 'bool[]' ($W * $H)
$queue = New-Object 'System.Collections.Generic.Queue[int]'
$queue.Enqueue((Idx $spawnForest[0] $spawnForest[1])); $reach[(Idx $spawnForest[0] $spawnForest[1])] = $true
while ($queue.Count -gt 0) {
    $i = $queue.Dequeue(); $cx = $i % $W; $cy = [math]::Floor($i / $W)
    foreach ($d in @(@(1, 0), @(-1, 0), @(0, 1), @(0, -1))) {
        $nx = $cx + $d[0]; $ny = $cy + $d[1]
        if ($nx -lt 0 -or $ny -lt 0 -or $nx -ge $W -or $ny -ge $H) { continue }
        $n = Idx $nx $ny
        if (-not $reach[$n] -and (Is-Open $nx $ny)) { $reach[$n] = $true; $queue.Enqueue($n) }
    }
}
# 꼭 가야 하는 자리가 모두 이어져 있는지 확인해요. 하나라도 막히면 맵을 쓰지 않고 멈춰요.
$mustReach = @(@('exit', 0, 14), @('default', $spawnDefault[0], $spawnDefault[1]), @('cushion', $cushion[0], $cushion[1]),
               @('boss door', 30, 14), @('boss room', 36, 14), @('grotto', 26, 25))
foreach ($m in $monsters) { $mustReach += , @($m[0], $m[1], $m[2]) }
$mustReach += , @($queen[0], $queen[1], $queen[2])
foreach ($gt in $gates) { $mustReach += , @('fog gate', $gt[0], $gt[1]) }
foreach ($p in $mustReach) {
    if (-not $reach[(Idx $p[1] $p[2])]) { throw "cave: $($p[0]) at ($($p[1]), $($p[2])) is blocked or cut off" }
}

# 빛 목록: 횃불은 칸 위쪽(y + 0.2)의 따뜻한 불, 수정은 칸 가운데의 숨 쉬는 푸른 빛, 연못 굴엔 물빛
$lightLines = foreach ($t in $torches) {
    '      { "x": ' + $t[0] + '.5, "y": ' + $t[1] + '.2, "radius": 110, "color": "#ffb060", "intensity": 1, "flicker": 0.35, "fx": "fx/torch_embers.json" }'
}
$lightLines += foreach ($c in $crystals) {
    '      { "x": ' + $c[0] + '.5, "y": ' + $c[1] + '.5, "radius": 96, "color": "#5fa3d0", "intensity": 0.8, "pulse": { "frequency": 0.3, "depth": 0.4 } }'
}
$lightLines += '      { "x": 23, "y": 25, "radius": 140, "color": "#5878ff", "intensity": 0.9, "pulse": { "frequency": 0.4, "depth": 0.5 } }'

$entityLines = @('    { "type": "save_point", "id": "cave_cushion", "x": ' + $cushion[0] + ', "y": ' + $cushion[1] + ', "display_name": "동굴 쉼터" }')
$entityLines += foreach ($m in $monsters) {
    '    { "type": "monster", "id": "' + $m[0] + '", "x": ' + $m[1] + ', "y": ' + $m[2] + ', "data": "' + $m[3] + '" }'
}
$entityLines += '    { "type": "monster", "id": "' + $queen[0] + '", "x": ' + $queen[1] + ', "y": ' + $queen[2] + ', "data": "monsters/crystal_queen.json" }'
$gateNumber = 0
$entityLines += foreach ($gt in $gates) {
    $gateNumber++
    '    { "type": "boss_gate", "id": "cave_gate_' + $gateNumber + '", "x": ' + $gt[0] + ', "y": ' + $gt[1] + ', "guards": "' + $queen[0] + '" }'
}

# 한 층(필름)을 맵 파일 글로 바꿔요: 한 줄에 한 행
function Format-Layer([string]$name, [string]$renderLayer, [int[]]$tiles) {
    $rows = for ($y = 0; $y -lt $H; $y++) {
        '        ' + (($tiles[($y * $W)..($y * $W + $W - 1)]) -join ', ')
    }
    return "    {`n      `"name`": `"$name`",`n      `"render_layer`": `"$renderLayer`",`n      `"tiles`": [`n" +
           ($rows -join ",`n") + "`n      ]`n    }"
}
$layers = @(
    (Format-Layer 'ground' 'ground' $ground),
    (Format-Layer 'objects' 'low_objects' $objects)
) -join ",`n"

$json = @"
{
  "schema_version": 1,
  "map_id": "cave",
  "display_name": "수정 동굴",
  "tileset": "tilesets/test_tiles.json",
  "tile_size": 32,
  "width": $W,
  "height": $H,
  "spawn_points": [
    { "id": "default", "x": $($spawnDefault[0]), "y": $($spawnDefault[1]) },
    { "id": "from_forest", "x": $($spawnForest[0]), "y": $($spawnForest[1]) }
  ],
  "exits": [
    { "area": { "x": 0, "y": 14, "w": 1, "h": 1 }, "to_map": "maps/test_forest.json", "to_spawn": "from_cave", "transition": "iris" }
  ],
  "entities": [
$($entityLines -join ",`n")
  ],
  "ambience": {
    "music": "cave",
    "ambient_light": "#1c1a30",
    "player_light": { "radius": 80, "color": "#ffe2b8", "intensity": 0.55 },
    "lights": [
$($lightLines -join ",`n")
    ]
  },
  "layers": [
$layers
  ]
}
"@

Save-Map (Join-Path $content 'maps\cave.json') $json
