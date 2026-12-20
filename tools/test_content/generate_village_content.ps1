# 이 파일은 무엇을 하나요?
# 마을 자료(18a)를 "그림판처럼" 자동으로 그려 주는 스크립트예요. 모두 직접 그린 도형이라 저작권 걱정이 없어요.
#
# 사용법 (저장소 맨 위 폴더에서):  powershell -NoProfile -File tools\test_content\generate_village_content.ps1
# 만들어지는 파일:
#   content/tilesets/village_tiles.bmp   마을 타일 판 (256x256: 위 3줄은 test_tiles.bmp 그대로, 아래 5줄이 집·울타리·우물·가판대)
#   content/npcs/{moka,danu,sol}.bmp     마을 사람 (96x48: 보통 / 숨 쉬기 / 눈 깜빡임, 칸 32x48)
#   content/npcs/{moka,danu,sol}_face.bmp  대화창 얼굴 (64x64)
#   content/npcs/talk_bubble.bmp         말풍선 표시 (16x16)
#   content/npcs/quest_marks.bmp         퀘스트 표시 "!"와 "?" (32x16, 18d)
#   content/maps/village.json            가로 32칸 x 세로 24칸 마을 (아래쪽 길이 초원으로 이어져요)
# 타일 성질(village_tiles.json), NPC 설명(npcs/*.json), 대화(dialogue/*.json)는 사람이 직접 고치는 파일이라 만들지 않아요.
# 이미 있는 village.json은 덮어쓰지 않아요(손으로 고친 배치 지키기). 처음 모양으로 되돌리려면 -OverwriteMaps를 붙여요.
# 분홍색(255,0,255)은 "투명"이라는 약속이에요.

param([switch]$OverwriteMaps)  # 붙이면 이미 있는 맵도 처음 모양으로 덮어써요

$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing

$root = Resolve-Path (Join-Path $PSScriptRoot '..\..')
$content = Join-Path $root 'content'
$transparent = [System.Drawing.Color]::FromArgb(255, 0, 255)
$ink = [System.Drawing.Color]::FromArgb(28, 22, 40)   # 바깥 테두리 (팔레트 0번 ink)

# 새 도화지 (그림, 붓). 처음엔 전체가 투명색이에요.
function New-Canvas([int]$width, [int]$height) {
    $bmp = New-Object System.Drawing.Bitmap($width, $height, [System.Drawing.Imaging.PixelFormat]::Format24bppRgb)
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::None
    $g.PixelOffsetMode = [System.Drawing.Drawing2D.PixelOffsetMode]::Half
    $g.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::NearestNeighbor
    $g.Clear($transparent)
    return @($bmp, $g)
}

# 빨강·초록·파랑(0~255)을 섞은 물감
function Brush([int]$r, [int]$gr, [int]$b) {
    return New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb($r, $gr, $b))
}

# BMP로 저장하고 도화지를 치워요
function Save-Bmp($bmp, [string]$path) {
    New-Item -ItemType Directory -Force (Split-Path $path) | Out-Null
    $bmp.Save($path, [System.Drawing.Imaging.ImageFormat]::Bmp)
    Write-Host "wrote $path"
}

# 맵 파일 저장: 글자 방식은 UTF-8(BOM 없음), 줄바꿈은 LF로 통일해요 (어느 컴퓨터에서 봐도 똑같게).
# 이미 있는 맵은 건드리지 않아요: 사람이 손으로 고친 배치(몬스터, 쿠션)가 사라지지 않게요.
# 처음 모양으로 되돌리고 싶을 때만 -OverwriteMaps를 붙여요.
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

# 그림 둘레의 투명한 점을 짙은 색으로 바꿔 1픽셀 테두리를 둘러요 (칸 너비마다 따로: 옆 칸으로 새지 않게)
function Add-Outline($bmp, [int]$frameWidth) {
    $w = $bmp.Width; $h = $bmp.Height
    $marks = @()
    for ($y = 0; $y -lt $h; $y++) {
        for ($x = 0; $x -lt $w; $x++) {
            if ($bmp.GetPixel($x, $y).ToArgb() -ne $transparent.ToArgb()) { continue }
            foreach ($d in @(@(1, 0), @(-1, 0), @(0, 1), @(0, -1))) {
                $nx = $x + $d[0]; $ny = $y + $d[1]
                if ($nx -lt 0 -or $ny -lt 0 -or $nx -ge $w -or $ny -ge $h) { continue }
                if ([math]::Floor($nx / $frameWidth) -ne [math]::Floor($x / $frameWidth)) { continue }
                if ($bmp.GetPixel($nx, $ny).ToArgb() -ne $transparent.ToArgb()) { $marks += , @($x, $y); break }
            }
        }
    }
    foreach ($m in $marks) { $bmp.SetPixel($m[0], $m[1], $ink) }
}

# ---------------------------------------------------------------- 타일셋 ----
$tile = 32
$canvas = New-Canvas (8 * $tile) (8 * $tile)
$bmp = $canvas[0]; $g = $canvas[1]
$rng = New-Object System.Random 18   # 정해진 씨앗: 다시 돌려도 같은 그림

# 1~24번: 초원 타일 판을 그대로 옮겨 붙여요 (풀·길·물·나무·가로등을 마을에서도 써요)
$base = [System.Drawing.Bitmap]::FromFile((Join-Path $content 'tilesets\test_tiles.bmp'))
$g.DrawImage($base, (New-Object System.Drawing.Rectangle(0, 0, 256, 96)), 0, 0, 256, 96, [System.Drawing.GraphicsUnit]::Pixel)
$base.Dispose()

# 이제부터 그릴 칸(1부터)을 골라 기준점으로 삼고, 그 칸 밖으로는 물감이 새지 않게 막아요
function Use-Tile([int]$id) {
    $script:ox = (($id - 1) % 8) * $tile
    $script:oy = [math]::Floor(($id - 1) / 8) * $tile
    $g.SetClip((New-Object System.Drawing.Rectangle($script:ox, $script:oy, $tile, $tile)))
}

# 지붕 한 벌 (위 왼·가운데·오른, 아래 왼·가운데·오른, 굴뚝). first: 첫 칸 번호
function Draw-Roof([int]$first, $main, $dark, $light) {
    $ridge = Brush 74 52 50
    for ($part = 0; $part -lt 3; $part++) {              # 0 왼쪽, 1 가운데, 2 오른쪽
        for ($row = 0; $row -lt 2; $row++) {             # 0 위(용마루), 1 아래(처마)
            Use-Tile ($first + $row * 3 + $part)
            $top = if ($row -eq 0) { 6 } else { 0 }      # 위쪽 줄은 지붕 위에 빈틈이 있어요
            $g.FillRectangle($main, $ox, $oy + $top, 32, 32 - $top)
            for ($y = $top + 4; $y -lt 32; $y += 7) {    # 기와 줄: 어두운 선과 엇갈린 세로 금, 밝은 윗면
                Box $dark 0 $y 32 2
                Box $light 0 ($y + 2) 32 1
                $shift = if ((($y - $top) / 7) % 2 -lt 1) { 0 } else { 5 }
                for ($x = $shift; $x -lt 32; $x += 10) { Box $dark $x ($y - 4) 1 4 }
            }
            if ($row -eq 0) { Box $ridge 0 5 32 4; Box (Brush 112 82 74) 0 5 32 1 }   # 용마루
            if ($row -eq 1) { Box $ridge 0 28 32 4; Box (Brush 46 34 42) 0 31 32 1 }  # 처마와 그 그늘
            $clear = New-Object System.Drawing.SolidBrush($transparent)
            if ($part -eq 0 -and $row -eq 0) { Poly $clear @(0, 0, 12, 0, 0, 32) ; Poly $ridge @(12, 5, 15, 5, 3, 32, 0, 32) }
            if ($part -eq 2 -and $row -eq 0) { Poly $clear @(20, 0, 32, 0, 32, 32) ; Poly $ridge @(17, 5, 20, 5, 32, 32, 29, 32) }
            if ($part -eq 0 -and $row -eq 1) { Box $ridge 0 0 3 32 }
            if ($part -eq 2 -and $row -eq 1) { Box $ridge 29 0 3 32 }
        }
    }
    # 굴뚝: 위 가운데 칸과 같은 지붕에 벽돌 굴뚝을 얹어요
    Use-Tile ($first + 6)
    $from = New-Object System.Drawing.Rectangle(((($first) % 8) * $tile), ([math]::Floor($first / 8) * $tile), 32, 32)
    $copy = $bmp.Clone($from, $bmp.PixelFormat)
    $g.DrawImage($copy, (New-Object System.Drawing.Rectangle($ox, $oy, 32, 32)), 0, 0, 32, 32, [System.Drawing.GraphicsUnit]::Pixel)
    $copy.Dispose()
    Box (Brush 122 82 74) 10 0 12 20
    Box (Brush 160 112 98) 11 4 5 3; Box (Brush 160 112 98) 17 8 4 3; Box (Brush 160 112 98) 11 12 5 3
    Box (Brush 74 52 50) 8 0 16 3
}
Draw-Roof 25 (Brush 190 86 72) (Brush 142 56 56) (Brush 220 124 98)     # 25~31 붉은 지붕 (31 = 굴뚝)
Draw-Roof 33 (Brush 82 116 168) (Brush 54 80 130) (Brush 120 156 200)   # 33~39 푸른 지붕 (39 = 굴뚝)

# 32·40 광장 돌바닥: 크기가 다른 납작한 돌들. 40번은 이끼 낀 모양
function Draw-Plaza([int]$id, [bool]$moss) {
    Use-Tile $id
    Box (Brush 138 130 124) 0 0 32 32                                   # 돌 사이 흙
    foreach ($s in @(@(1, 1, 13, 9), @(16, 1, 15, 9), @(1, 12, 9, 9), @(12, 12, 11, 9), @(25, 12, 6, 9),
                     @(1, 23, 15, 8), @(18, 23, 13, 8))) {
        $v = $rng.Next(-8, 9)
        Box (Brush (188 + $v) (180 + $v) (168 + $v)) $s[0] $s[1] $s[2] $s[3]
        Box (Brush 214 206 192) $s[0] $s[1] $s[2] 1                     # 위쪽 빛
        Box (Brush 162 152 144) $s[0] ($s[1] + $s[3] - 1) $s[2] 1       # 아래쪽 그늘
    }
    if ($moss) { Box (Brush 108 150 84) 10 10 5 3; Box (Brush 108 150 84) 22 21 6 2; Box (Brush 130 172 98) 11 10 2 1 }
}
Draw-Plaza 32 $false
Draw-Plaza 40 $true

# 벽: 크림색 회벽 + 나무 기둥. 41~43 윗벽(왼·가운데·오른), 44 창문, 45 문 위, 46 문 아래, 47~49 아랫벽(돌 받침)
$plaster = Brush 236 220 188; $plasterDark = Brush 210 190 156
$beam = Brush 122 84 58; $beamDark = Brush 92 60 44
function Draw-Wall([int]$id, [int]$side, [bool]$lower) {
    Use-Tile $id
    Box $plaster 0 0 32 32
    for ($i = 0; $i -lt 6; $i++) { Box $plasterDark ($rng.Next(2, 28)) ($rng.Next(6, 26)) 3 1 }   # 회벽 얼룩
    if ($lower) {
        Box (Brush 120 116 124) 0 23 32 9                                # 돌 받침
        for ($x = 1; $x -lt 32; $x += 8) { Box (Brush 156 152 160) $x 24 6 3; Box (Brush 156 152 160) (($x + 3) % 30) 28 6 3 }
    } else {
        Box (Brush 176 156 128) 0 0 32 3                                 # 처마 그늘
        Box $beam 0 28 32 4; Box $beamDark 0 31 32 1                     # 가로 나무
    }
    if ($side -lt 0) { Box $beam 0 0 4 32; Box $beamDark 3 0 1 32 }      # 왼쪽 기둥
    if ($side -gt 0) { Box $beam 28 0 4 32; Box $beamDark 28 0 1 32 }    # 오른쪽 기둥
}
Draw-Wall 41 -1 $false; Draw-Wall 42 0 $false; Draw-Wall 43 1 $false
Draw-Wall 44 0 $false
Box $beamDark 6 6 20 19; Box (Brush 120 176 204) 8 8 16 15               # 창틀과 유리
Box (Brush 176 216 230) 9 9 6 6; Box $beam 15 8 2 15; Box $beam 8 15 16 2 # 유리 반짝, 창살
Box (Brush 96 140 70) 5 25 22 4; Box (Brush 236 112 128) 7 24 3 3; Box (Brush 248 216 96) 14 24 3 3; Box (Brush 236 112 128) 21 24 3 3  # 꽃 상자
Draw-Wall 45 0 $false
Box $plaster 0 26 32 6
Box $beamDark 5 5 22 27; Box (Brush 156 102 64) 7 8 18 24                # 문틀, 문 위쪽
Box (Brush 128 80 52) 12 8 1 24; Box (Brush 128 80 52) 19 8 1 24
Box (Brush 250 220 140) 13 12 6 6; Box $beamDark 15 12 1 6               # 문의 작은 창 (따뜻한 빛)
Draw-Wall 46 0 $true
Box $beamDark 5 0 22 30; Box (Brush 156 102 64) 7 0 18 28                # 문 아래쪽
Box (Brush 128 80 52) 12 0 1 28; Box (Brush 128 80 52) 19 0 1 28
Box (Brush 240 200 96) 22 3 2 3                                          # 손잡이
Box (Brush 168 160 156) 4 28 24 4                                        # 문 앞 디딤돌
Draw-Wall 47 -1 $true; Draw-Wall 48 0 $true; Draw-Wall 49 1 $true

# 50 울타리(가로), 51 울타리 끝 기둥
Use-Tile 50
Box $beam 0 12 32 4; Box $beamDark 0 15 32 1; Box $beam 0 21 32 4; Box $beamDark 0 24 32 1
foreach ($x in 4, 20) { Box (Brush 150 106 72) $x 7 6 23; Box $beamDark ($x + 5) 7 1 23; Box (Brush 178 132 92) ($x + 1) 6 4 2 }
Use-Tile 51
Box $beam 0 12 32 4; Box $beam 0 21 32 4; Box $beamDark 0 15 32 1; Box $beamDark 0 24 32 1
Box (Brush 150 106 72) 11 4 9 27; Box $beamDark 19 4 1 27; Box (Brush 178 132 92) 12 2 7 3

# 52 우물 몸통, 60 우물 지붕 (지붕은 바로 위 칸, 높은 물건)
Use-Tile 52
Oval (Brush 100 98 108) 2 8 28 22; Oval (Brush 152 150 162) 2 5 28 18    # 돌 우물
Oval (Brush 40 60 96) 7 8 18 11; Oval (Brush 84 128 186) 9 11 12 5       # 물
foreach ($p in @(@(4, 18), @(11, 23), @(19, 23), @(25, 17))) { Box (Brush 128 126 138) $p[0] $p[1] 5 3 }
Box $beam 3 0 3 15; Box $beam 26 0 3 15                                  # 기둥
Use-Tile 60
Box $beam 3 18 3 14; Box $beam 26 18 3 14
Poly (Brush 190 86 72) @(16, 4, 32, 20, 0, 20); Poly (Brush 220 124 98) @(16, 4, 20, 8, 6, 20, 0, 20)
Box (Brush 142 56 56) 0 19 32 3
Box (Brush 168 140 96) 15 22 2 10                                        # 두레박 줄

# 53 나무 상자와 사과, 54·55 가판대(왼·오른), 57·58 가판대 천막(위 칸)
Use-Tile 53
Box (Brush 168 120 76) 4 12 24 18; Box $beamDark 4 29 24 1
foreach ($y in 12, 18, 24) { Box $beam 4 $y 24 1 }
Box $beam 4 12 2 18; Box $beam 26 12 2 18
foreach ($a in @(@(6, 7), @(12, 6), @(18, 7), @(22, 9), @(9, 10), @(15, 9))) { Oval (Brush 210 72 64) $a[0] $a[1] 6 6; Box (Brush 244 148 120) ($a[0] + 1) ($a[1] + 1) 2 1 }
function Draw-Stall([int]$id, [bool]$right) {
    Use-Tile $id
    Box (Brush 176 126 82) 0 8 32 6; Box (Brush 206 156 106) 0 8 32 1    # 판매대 윗면
    Box $beam 0 14 32 14; Box $beamDark 0 14 32 1
    for ($x = 3; $x -lt 32; $x += 7) { Box $beamDark $x 15 1 13 }
    if ($right) { Box $beamDark 28 0 3 31 } else { Box $beamDark 1 0 3 31 }   # 천막 기둥
    if ($right) {                                                        # 물약 병 셋
        foreach ($b in @(@(5, 96, 190, 112), @(13, 92, 150, 228), @(20, 226, 92, 104))) {
            Box (Brush 232 232 240) ($b[0] + 1) 1 2 3; Box (Brush $b[1] $b[2] $b[3]) $b[0] 3 5 6; Box (Brush 244 248 255) $b[0] 4 1 2
        }
    } else {                                                             # 바구니의 빵과 잎
        Box (Brush 150 104 60) 8 5 18 5
        foreach ($x in 9, 15, 21) { Oval (Brush 232 176 96) $x 1 6 6; Box (Brush 250 212 144) ($x + 1) 2 2 1 }
    }
}
Draw-Stall 54 $false; Draw-Stall 55 $true
foreach ($id in 57, 58) {
    Use-Tile $id
    for ($x = 0; $x -lt 32; $x += 8) {                                   # 줄무늬 천막, 끝은 물결
        $c = if (($x / 8) % 2 -eq 0) { Brush 238 226 200 } else { Brush 96 158 120 }
        Box $c $x 10 8 15; Oval $c $x 20 8 9
    }
    Box (Brush 255 246 224) 0 10 32 1; Box (Brush 70 118 92) 0 8 32 2
    if ($id -eq 57) { Box $beamDark 1 24 3 8 } else { Box $beamDark 28 24 3 8 }
}

# 56 길 안내판
Use-Tile 56
Box $beam 14 10 4 21; Box $beamDark 17 10 1 21
Poly (Brush 196 148 98) @(3, 5, 25, 5, 30, 10, 25, 15, 3, 15); Box (Brush 222 178 126) 3 5 22 1
Box $beamDark 7 8 13 1; Box $beamDark 7 11 10 1

# 59 잡화점 간판 (윗벽에 주머니 그림이 걸려 있어요)
Draw-Wall 59 0 $false
Box $beamDark 7 5 18 2; Box $beamDark 10 7 1 3; Box $beamDark 21 7 1 3
Box (Brush 110 72 50) 6 9 20 17; Box (Brush 222 178 126) 7 10 18 15
Oval (Brush 178 112 60) 10 13 12 11; Box (Brush 178 112 60) 13 11 6 4; Box (Brush 240 200 96) 12 14 8 1; Box (Brush 250 220 120) 15 18 2 3

Save-Bmp $bmp (Join-Path $content 'tilesets\village_tiles.bmp')
$g.Dispose(); $bmp.Dispose()

# -------------------------------------------------------------- 마을 사람 ----
# 세 사람의 색 (살색, 머리, 옷 ...). 모두 이 게임만의 인물이에요.
$people = @{
    moka = @{ skin = (Brush 248 216 188); shade = (Brush 222 176 148); hair = (Brush 150 94 62); hairDark = (Brush 112 66 48); hairLight = (Brush 190 130 88)
              top = (Brush 244 234 212); topDark = (Brush 214 198 172); bottom = (Brush 140 90 84); bottomDark = (Brush 108 66 66); apron = (Brush 96 158 120); apronDark = (Brush 70 122 92)
              boots = (Brush 98 64 54); iris = (Brush 84 140 92); back = (Brush 150 186 148); back2 = (Brush 176 206 168) }
    danu = @{ skin = (Brush 238 204 178); shade = (Brush 208 164 138); hair = (Brush 226 226 232); hairDark = (Brush 178 178 194); hairLight = (Brush 250 250 254)
              top = (Brush 112 86 134); topDark = (Brush 82 62 104); bottom = (Brush 112 86 134); bottomDark = (Brush 82 62 104); apron = (Brush 214 178 96); apronDark = (Brush 170 134 70)
              boots = (Brush 80 58 52); iris = (Brush 92 98 130); back = (Brush 166 150 190); back2 = (Brush 190 178 210) }
    sol  = @{ skin = (Brush 252 220 194); shade = (Brush 228 180 152); hair = (Brush 226 134 66); hairDark = (Brush 178 92 48); hairLight = (Brush 248 178 102)
              top = (Brush 250 210 92); topDark = (Brush 214 166 62); bottom = (Brush 78 108 150); bottomDark = (Brush 56 80 118); apron = (Brush 250 210 92); apronDark = (Brush 214 166 62)
              boots = (Brush 120 74 56); iris = (Brush 132 84 52); back = (Brush 236 200 150); back2 = (Brush 246 220 176) }
}
$lash = Brush 52 36 48; $white = Brush 255 255 255; $blush = Brush 242 158 152

# 한 사람을 한 칸에 그려요. b: 윗몸을 내리는 양(숨 쉬기), closed: 눈 감기
# 발바닥은 y=46 (NPC 설명 파일의 origin과 같아요). 아이(sol)는 다리가 짧아 윗몸이 5픽셀 아래예요.
function Draw-Villager([string]$name, [int]$b, [bool]$closed) {
    $p = $people[$name]
    $d = $b + $(if ($name -eq 'sol') { 5 } else { 0 })
    # 다람쥐 꼬리 (아이): 몸 뒤에서 위로 말려요
    if ($name -eq 'sol') {
        Oval $p.hairDark 20 (22 + $b) 10 20; Oval $p.hair 21 (23 + $b) 8 17; Oval $p.hairLight 23 (24 + $b) 4 9
    }
    # 뒷머리 (모카: 어깨까지 오는 단발)
    if ($name -eq 'moka') { Box $p.hairDark 7 (12 + $d) 18 13 }
    # 다리와 신발
    if ($name -eq 'sol') {
        Box $p.skin 12 40 3 4; Box $p.skin 17 40 3 4
    } elseif ($name -eq 'moka') {
        Box $p.bottomDark 12 38 3 6; Box $p.bottomDark 17 38 3 6
    }
    Box $p.boots 11 43 5 3; Box $p.boots 16 43 5 3
    # 옷
    if ($name -eq 'danu') {            # 긴 로브
        Poly $p.top @(10, (24 + $d), 22, (24 + $d), 25, 44, 7, 44)
        Box $p.topDark 20 (28 + $d) 2 15; Box $p.apron 7 42 18 2; Box $p.apron 15 (24 + $d) 2 19
    } elseif ($name -eq 'moka') {      # 블라우스 + 긴치마 + 앞치마
        Poly $p.bottom @(10, (30 + $d), 22, (30 + $d), 24, 40, 8, 40)
        Box $p.top 11 (22 + $d) 10 9
        Box $p.apron 12 (26 + $d) 8 5; Poly $p.apron @(11, (31 + $d), 21, (31 + $d), 22, 38, 10, 38)
        Box $p.apronDark 11 (30 + $d) 10 1; Box $p.apronDark 14 (33 + $d) 4 1
    } else {                           # 노란 셔츠 + 반바지
        Box $p.bottom 11 36 10 5; Box $p.bottomDark 15 38 2 3
        Box $p.top 11 (22 + $d) 10 (10 - $b); Box $p.topDark 19 (24 + $d) 2 7
    }
    # 팔과 손
    $armLen = if ($name -eq 'sol') { 4 } else { 6 }
    Box $p.top 8 (23 + $d) 3 $armLen; Box $p.top 21 (23 + $d) 3 $armLen
    Box $p.topDark 8 (22 + $d + $armLen) 3 1; Box $p.topDark 21 (22 + $d + $armLen) 3 1
    Box $p.skin 8 (23 + $d + $armLen) 3 3; Box $p.skin 21 (23 + $d + $armLen) 3 3
    if ($name -eq 'danu') { Box (Brush 140 98 62) 25 (20 + $b) 2 (26 - $b); Oval (Brush 170 124 80) 23 (16 + $b) 6 6 }  # 지팡이
    # 얼굴과 머리
    Oval $p.skin 9 (8 + $d) 14 15
    if ($name -eq 'danu') {            # 정수리는 흰머리, 큰 흰 수염
        Box $p.hair 9 (7 + $d) 14 4; Box $p.hair 8 (10 + $d) 3 7; Box $p.hair 21 (10 + $d) 3 7
        Oval $p.hairDark 9 (17 + $d) 14 14; Oval $p.hair 9 (16 + $d) 14 13; Box $p.skin 12 (14 + $d) 8 5
        Box $p.hair 11 (18 + $d) 10 2; Box $p.hairLight 13 (21 + $d) 1 6; Box $p.hairLight 17 (22 + $d) 1 5
    } else {
        Box $p.hair 9 (6 + $d) 14 6; Box $p.hair 8 (8 + $d) 16 3
        Box $p.hair 10 (12 + $d) 3 2; Box $p.hair 15 (12 + $d) 3 1; Box $p.hair 19 (12 + $d) 3 2
        Box $p.hairLight 12 (7 + $d) 5 1
    }
    switch ($name) {
        'moka' {                       # 처진 강아지 귀와 옆머리, 두건
            Box $p.hair 7 (11 + $d) 3 11; Box $p.hair 22 (11 + $d) 3 11
            Oval $p.hairDark 4 (8 + $d) 6 11; Oval $p.hairDark 22 (8 + $d) 6 11
            Box $p.apron 9 (5 + $d) 14 3; Box $p.apronDark 9 (7 + $d) 14 1
        }
        'danu' {                       # 길게 누운 토끼 귀, 동그란 안경
            Oval $p.hair 5 (1 + $d) 5 12; Oval $p.hair 22 (1 + $d) 5 12
            Box (Brush 238 190 190) 7 (4 + $d) 1 6; Box (Brush 238 190 190) 24 (4 + $d) 1 6
        }
        'sol' {                        # 뾰족한 다람쥐 귀
            Poly $p.hair @(9, (8 + $d), 9, (1 + $d), 14, (6 + $d)); Poly $p.hair @(18, (6 + $d), 23, (1 + $d), 23, (8 + $d))
            Box $p.hairLight 10 (4 + $d) 1 3; Box $p.hairLight 21 (4 + $d) 1 3
            Box $p.hair 8 (11 + $d) 2 5; Box $p.hair 22 (11 + $d) 2 5
        }
    }
    # 눈, 볼, 입
    if ($closed) {
        Box $lash 11 (16 + $d) 3 1; Box $lash 18 (16 + $d) 3 1
    } else {
        Box $lash 11 (14 + $d) 3 1; Box $lash 18 (14 + $d) 3 1
        Box $p.iris 12 (15 + $d) 2 3; Box $p.iris 18 (15 + $d) 2 3
        Box $white 12 (15 + $d) 1 1; Box $white 18 (15 + $d) 1 1
    }
    if ($name -eq 'danu') {
        $rim = Brush 196 158 84
        foreach ($x in 10, 17) { Box $rim $x (13 + $d) 5 1; Box $rim $x (18 + $d) 5 1; Box $rim $x (13 + $d) 1 6; Box $rim ($x + 4) (13 + $d) 1 6 }
        Box $rim 15 (15 + $d) 2 1
    } else {
        Box $blush 10 (19 + $d) 2 1; Box $blush 20 (19 + $d) 2 1
        Box $p.shade 15 (20 + $d) 2 1
    }
}
foreach ($name in 'moka', 'danu', 'sol') {
    $canvas = New-Canvas 96 48
    $bmp = $canvas[0]; $g = $canvas[1]; $oy = 0
    $ox = 0;  Draw-Villager $name 0 $false    # 보통
    $ox = 32; Draw-Villager $name 1 $false    # 숨 쉬기: 윗몸이 1픽셀 내려가요
    $ox = 64; Draw-Villager $name 0 $true     # 눈 깜빡임
    Add-Outline $bmp 32
    Save-Bmp $bmp (Join-Path $content "npcs\$name.bmp")
    $g.Dispose(); $bmp.Dispose()
}

# ---------------------------------------------------------------- 얼굴 ----
# 대화창 얼굴 (64x64, 배경까지 꽉 찬 그림). 서 있는 그림과 같은 색·같은 귀로 그려요.
function Draw-Face([string]$name) {
    $p = $people[$name]
    Box $p.back 0 0 64 64; Oval $p.back2 6 4 52 52                         # 배경과 둥근 빛
    $line = New-Object System.Drawing.SolidBrush($ink)
    if ($name -eq 'sol') { Oval $line 42 18 24 46; Oval $p.hairDark 43 19 22 44; Oval $p.hair 45 22 18 38; Oval $p.hairLight 50 25 8 18 }  # 꼬리
    # 어깨
    Poly $line @(9, 64, 14, 52, 26, 48, 38, 48, 50, 52, 55, 64); Poly $p.top @(11, 64, 15, 53, 26, 49, 38, 49, 49, 53, 53, 64)
    if ($name -eq 'moka') { Box $p.apron 20 54 4 10; Box $p.apron 40 54 4 10; Box $p.apron 22 59 20 5; Box $p.topDark 28 50 8 2 }
    if ($name -eq 'danu') { Box $p.apron 15 56 3 8; Box $p.apron 46 56 3 8 }
    if ($name -eq 'sol') { Box $p.topDark 24 50 16 2; Box $p.topDark 31 52 2 12 }
    Box $p.shade 27 44 10 7                                                # 목
    # 뒷머리와 귀 (얼굴 뒤)
    switch ($name) {
        'moka' { Oval $line 9 8 46 35; Oval $p.hairDark 10 9 44 33 }
        'danu' {
            foreach ($x in 8, 44) { Oval $line $x 0 12 32; Oval $p.hair ($x + 1) 1 10 30; Oval (Brush 238 190 190) ($x + 4) 5 4 20 }
            Oval $line 11 8 42 38; Oval $p.hairDark 12 9 40 36
        }
        'sol' {
            Poly $line @(11, 26, 9, 3, 28, 13); Poly $p.hair @(12, 24, 11, 6, 26, 14); Poly $p.hairLight @(14, 18, 13, 10, 20, 14)
            Poly $line @(36, 13, 55, 3, 53, 26); Poly $p.hair @(38, 14, 53, 6, 52, 24); Poly $p.hairLight @(44, 14, 51, 10, 50, 18)
            Oval $line 10 10 44 38; Oval $p.hairDark 11 11 42 36
        }
    }
    # 얼굴
    Oval $line 14 13 36 36; Oval $p.skin 15 14 34 34; Oval $p.shade 22 42 20 5; Oval $p.skin 20 37 24 9
    # 눈: 속눈썹, 흰자, 눈동자, 반짝임 (촌장은 웃는 눈)
    foreach ($x in 20, 36) {
        if ($name -eq 'danu') {
            Box $lash $x 30 2 1; Box $lash ($x + 2) 29 4 1; Box $lash ($x + 6) 30 2 1
        } else {
            Box $lash $x 25 8 2; Box $white ($x + 1) 27 6 7; Box $p.iris ($x + 2) 26 5 8; Box $lash ($x + 3) 28 3 4; Box $white ($x + 2) 27 2 2; Box $white ($x + 5) 31 1 2
        }
    }
    if ($name -ne 'danu') { Oval $blush 17 36 6 3; Oval $blush 41 36 6 3 }
    # 앞머리, 입, 꾸미개
    switch ($name) {
        'moka' {
            Poly $p.hair @(12, 30, 14, 14, 26, 8, 38, 8, 50, 14, 52, 30, 47, 22, 42, 24, 36, 19, 30, 24, 23, 20, 17, 24)
            Poly $p.hairLight @(20, 15, 30, 11, 38, 12, 28, 14)
            Oval $line 4 12 14 28; Oval $p.hair 5 13 12 26; Oval $p.hairDark 8 18 6 18           # 처진 귀
            Oval $line 46 12 14 28; Oval $p.hair 47 13 12 26; Oval $p.hairDark 50 18 6 18
            Poly $line @(11, 16, 20, 5, 44, 5, 53, 16, 44, 12, 20, 12); Poly $p.apron @(13, 14, 21, 6, 43, 6, 51, 14, 43, 11, 21, 11)  # 두건
            foreach ($x in 22, 31, 40) { Box $white $x 8 2 1 }
            Box $lash 28 39 2 1; Box $lash 30 40 4 1; Box $lash 34 39 2 1                          # 웃는 입
        }
        'danu' {
            Poly $p.hair @(13, 28, 14, 14, 26, 8, 38, 8, 50, 14, 51, 28, 45, 18, 32, 14, 19, 18)
            Box $p.hair 18 22 10 3; Box $p.hair 36 22 10 3                                        # 두꺼운 눈썹
            $rim = Brush 196 158 84
            foreach ($x in 17, 34) { Box $rim ($x + 2) 25 9 1; Box $rim ($x + 2) 35 9 1; Box $rim $x 27 1 7; Box $rim ($x + 12) 27 1 7; Box $rim ($x + 1) 26 1 1; Box $rim ($x + 11) 26 1 1; Box $rim ($x + 1) 34 1 1; Box $rim ($x + 11) 34 1 1 }
            Box $rim 30 29 4 1
            Poly $line @(15, 36, 24, 38, 40, 38, 49, 36, 46, 54, 32, 62, 18, 54); Poly $p.hair @(16, 38, 24, 39, 40, 39, 48, 38, 45, 53, 32, 60, 19, 53)  # 수염
            Poly $p.hairLight @(24, 41, 28, 41, 26, 54); Poly $p.hairLight @(35, 41, 38, 41, 36, 55)
            Oval $p.hair 20 35 12 6; Oval $p.hair 32 35 12 6; Oval $p.shade 29 33 6 4; Box $lash 30 41 4 1
        }
        'sol' {
            Poly $p.hair @(13, 30, 13, 18, 24, 10, 40, 10, 51, 18, 51, 30, 46, 22, 42, 26, 37, 19, 32, 25, 26, 19, 21, 26, 18, 22)
            Poly $p.hair @(28, 11, 33, 4, 36, 11); Poly $p.hairLight @(20, 17, 30, 12, 38, 14, 28, 15)
            Box $lash 27 38 10 1; Box (Brush 190 84 80) 28 39 8 3; Box $white 29 39 6 1            # 활짝 웃는 입
            Box $p.shade 24 34 1 1; Box $p.shade 22 35 1 1; Box $p.shade 39 34 1 1; Box $p.shade 41 35 1 1  # 주근깨
        }
    }
}
foreach ($name in 'moka', 'danu', 'sol') {
    $canvas = New-Canvas 64 64
    $bmp = $canvas[0]; $g = $canvas[1]; $ox = 0; $oy = 0
    Draw-Face $name
    Save-Bmp $bmp (Join-Path $content "npcs\${name}_face.bmp")
    $g.Dispose(); $bmp.Dispose()
}

# 말풍선 표시 (16x16): 말을 걸 수 있는 사람 머리 위에 떠요. 아래 꼬리 끝이 (8, 15)
$canvas = New-Canvas 16 16
$bmp = $canvas[0]; $g = $canvas[1]; $ox = 0; $oy = 0
Box (Brush 255 250 236) 2 2 12 8; Box (Brush 255 250 236) 1 3 14 6
Poly (Brush 255 250 236) @(6, 10, 10, 10, 8, 14)
foreach ($x in 4, 7, 10) { Box (Brush 112 86 134) $x 5 2 2 }
Add-Outline $bmp 16
Save-Bmp $bmp (Join-Path $content 'npcs\talk_bubble.bmp')
$g.Dispose(); $bmp.Dispose()

# 퀘스트 표시 (18d, 16x16 두 칸): 금빛 "!" = 줄 퀘스트가 있어요, 연두 "?" = 줄 보상이 있어요. 왼쪽 위는 밝게
$canvas = New-Canvas 32 16
$bmp = $canvas[0]; $g = $canvas[1]; $ox = 0; $oy = 0
$gold = Brush 255 204 92; $goldLight = Brush 255 240 180
Box $gold 6 2 4 5; Box $gold 7 7 2 2; Box $gold 6 11 4 3
Box $goldLight 6 2 2 3; Box $goldLight 6 11 2 1
$mint = Brush 130 222 140; $mintLight = Brush 214 255 206
Box $mint 21 2 6 2; Box $mint 20 3 3 3; Box $mint 25 3 3 4; Box $mint 23 6 4 2; Box $mint 23 7 2 2; Box $mint 22 11 4 3
Box $mintLight 21 2 4 1; Box $mintLight 20 3 1 2; Box $mintLight 22 11 2 1
Add-Outline $bmp 16
Save-Bmp $bmp (Join-Path $content 'npcs\quest_marks.bmp')
$g.Dispose(); $bmp.Dispose()

# ---------------------------------------------------------------- 마을 맵 ----
$W = 32; $H = 24
$ground = New-Object 'int[]' ($W * $H)
$decor = New-Object 'int[]' ($W * $H)
$objects = New-Object 'int[]' ($W * $H)
$canopy = New-Object 'int[]' ($W * $H)
$rng = New-Object System.Random 181
function Idx([int]$x, [int]$y) { return $y * $W + $x }
# 주의: PowerShell은 대소문자를 구별하지 않아요. $W·$H가 있는 동안 $w·$h라는 이름을 쓰면 맵 크기가 바뀌어요!
# 네모 영역을 한 타일로 채워요
function Fill($layer, [int]$x0, [int]$y0, [int]$x1, [int]$y1, [int]$id) {
    for ($y = $y0; $y -le $y1; $y++) { for ($x = $x0; $x -le $x1; $x++) { $layer[(Idx $x $y)] = $id } }
}

# 바닥: 풀 (12%는 짙은 풀)
for ($i = 0; $i -lt $ground.Length; $i++) { $ground[$i] = if ($rng.NextDouble() -lt 0.12) { 2 } else { 1 } }
# 흙길: 광장 -> 초원(아래), 집 문 -> 광장
Fill $ground 15 15 16 23 3      # 남쪽 큰길 (초원으로)
Fill $ground 6 8 6 11 3         # 잡화점 문 앞
Fill $ground 6 11 11 11 3
Fill $ground 24 8 24 11 3       # 촌장 집 문 앞
Fill $ground 20 11 24 11 3
Fill $ground 5 19 5 20 3        # 작은 집 문 앞
Fill $ground 5 20 14 20 3
Fill $ground 17 17 20 17 3      # 연못으로
# 돌 광장
for ($y = 9; $y -le 14; $y++) { for ($x = 12; $x -le 19; $x++) { $ground[(Idx $x $y)] = if ($rng.NextDouble() -lt 0.18) { 40 } else { 32 } } }
# 연못 (모래 테두리)
Fill $ground 22 15 28 20 10
Fill $ground 23 16 27 19 4

# 집 한 채: (x, y)는 지붕 왼쪽 위 칸, wide: 너비(칸), roof: 지붕 첫 타일 번호, door: 문이 있는 칸(왼쪽부터 0)
# 지붕 첫 줄은 높은 물건(캐릭터가 뒤로 지나갈 수 있어요), 나머지는 막힌 물건이에요.
function Put-House([int]$x, [int]$y, [int]$wide, [int]$roof, [int]$door, [int]$chimney, [int[]]$windows, [int]$sign) {
    for ($i = 0; $i -lt $wide; $i++) {
        $part = if ($i -eq 0) { 0 } elseif ($i -eq $wide - 1) { 2 } else { 1 }
        $canopy[(Idx ($x + $i) $y)] = if ($i -eq $chimney) { $roof + 6 } else { $roof + $part }
        $objects[(Idx ($x + $i) ($y + 1))] = $roof + 3 + $part
        $upper = 41 + $part
        if ($i -eq $door) { $upper = 45 } elseif ($windows -contains $i) { $upper = 44 } elseif ($i -eq $sign) { $upper = 59 }
        $objects[(Idx ($x + $i) ($y + 2))] = $upper
        $objects[(Idx ($x + $i) ($y + 3))] = if ($i -eq $door) { 46 } else { 47 + $part }
    }
}
Put-House 4 4 5 25 2 1 @(1) 3       # 잡화점 (붉은 지붕, 문 6, 창 5, 간판 7)
Put-House 22 4 5 33 2 3 @(1, 3) -1  # 촌장 집 (푸른 지붕, 문 24, 창 23·25)
Put-House 3 15 4 25 2 -1 @(1) -1    # 작은 집 (문 5, 창 4)

# 우물, 가판대, 상자, 안내판, 울타리
$objects[(Idx 16 11)] = 52; $canopy[(Idx 16 10)] = 60
$objects[(Idx 10 9)] = 54; $objects[(Idx 11 9)] = 55; $canopy[(Idx 10 8)] = 57; $canopy[(Idx 11 8)] = 58
$objects[(Idx 8 8)] = 53; $objects[(Idx 9 9)] = 53
$objects[(Idx 18 20)] = 56
foreach ($x in 8..12) { $objects[(Idx $x 22)] = 50 }; $objects[(Idx 13 22)] = 51
foreach ($x in 19..24) { $objects[(Idx $x 22)] = 50 }; $objects[(Idx 18 22)] = 51
foreach ($x in 22..27) { $objects[(Idx $x 13)] = 50 }; $objects[(Idx 21 13)] = 51; $objects[(Idx 28 13)] = 51
# 나무 (밑동 + 바로 위 칸 나뭇잎)
foreach ($t in @(@(2, 3), @(11, 3), @(14, 4), @(18, 3), @(20, 6), @(29, 4), @(29, 9), @(2, 10), @(2, 13), @(9, 16), @(10, 14),
                 @(2, 21), @(6, 22), @(30, 15), @(29, 21), @(26, 22), @(20, 19))) {
    $objects[(Idx $t[0] $t[1])] = 6
    $canopy[(Idx $t[0] ($t[1] - 1))] = 7
}
# 가로등: 밤에 켜지는 빛과 짝이에요
$lanterns = @(@(13, 8), @(20, 14), @(11, 15), @(17, 19), @(8, 12))
foreach ($l in $lanterns) { $objects[(Idx $l[0] $l[1])] = 13 }
# 덤불로 맵 가장자리를 막고, 아래쪽 길만 열어요
for ($x = 0; $x -lt $W; $x++) { $objects[(Idx $x 0)] = 18; if ($x -lt 15 -or $x -gt 16) { $objects[(Idx $x ($H - 1))] = 18 } }
for ($y = 0; $y -lt $H; $y++) { $objects[(Idx 0 $y)] = 18; $objects[(Idx ($W - 1) $y)] = 18 }
# 꽃: 풀 위 빈칸에 9%, 촌장 집 앞 꽃밭은 빽빽하게
for ($y = 1; $y -lt $H - 1; $y++) {
    for ($x = 1; $x -lt $W - 1; $x++) {
        $i = Idx $x $y
        $garden = ($y -eq 12 -and $x -ge 22 -and $x -le 27)
        $chance = if ($garden) { 0.9 } else { 0.09 }
        if ($ground[$i] -le 2 -and $objects[$i] -eq 0 -and $rng.NextDouble() -lt $chance) { $decor[$i] = 9 }
    }
}

# 필름 한 장을 JSON 글자로 (맵 한 줄 = 파일 한 줄)
function Format-Layer([string]$name, [string]$renderLayer, [int[]]$tiles) {
    $rows = for ($y = 0; $y -lt $H; $y++) { '        ' + (($tiles[($y * $W)..($y * $W + $W - 1)]) -join ', ') }
    return "    {`n      `"name`": `"$name`",`n      `"render_layer`": `"$renderLayer`",`n      `"tiles`": [`n" +
           ($rows -join ",`n") + "`n      ]`n    }"
}
$layers = @(
    (Format-Layer 'ground' 'ground' $ground), (Format-Layer 'decor' 'ground_decor' $decor),
    (Format-Layer 'objects' 'low_objects' $objects), (Format-Layer 'canopy' 'high_objects' $canopy)
) -join ",`n"
$lights = @()
foreach ($l in $lanterns) { $lights += '      { "x": ' + $l[0] + '.5, "y": ' + $l[1] + '.2, "radius": 100, "color": "#ffd890", "intensity": 0.95, "flicker": 0.08, "night_only": true }' }
# 창문 불빛: 밤이면 집 안이 따뜻하게 켜져요
foreach ($spot in @(@(5, 6), @(23, 6), @(25, 6), @(4, 17))) { $lights += '      { "x": ' + $spot[0] + '.5, "y": ' + $spot[1] + '.6, "radius": 46, "color": "#ffc878", "intensity": 0.9, "flicker": 0.04, "night_only": true }' }

$json = @"
{
  "schema_version": 1,
  "map_id": "village",
  "display_name": "햇살 마을",
  "tileset": "tilesets/village_tiles.json",
  "tile_size": 32,
  "width": $W,
  "height": $H,
  "spawn_points": [
    { "id": "default", "x": 15, "y": 17 },
    { "id": "from_meadow", "x": 15, "y": 21 }
  ],
  "exits": [
    { "area": { "x": 15, "y": 23, "w": 2, "h": 1 }, "to_map": "maps/test_meadow.json", "to_spawn": "from_village", "transition": "fade" }
  ],
  "entities": [
    { "type": "save_point", "id": "village_cushion", "x": 13, "y": 17, "display_name": "햇살 마을" },
    { "type": "npc", "id": "village_moka", "x": 12, "y": 9, "data": "npcs/moka.json" },
    { "type": "npc", "id": "village_danu", "x": 18, "y": 11, "data": "npcs/danu.json" },
    { "type": "npc", "id": "village_sol", "x": 21, "y": 17, "data": "npcs/sol.json" }
  ],
  "ambience": {
    "music": "village",
    "ambient_fx": ["fx/petals.json"],
    "night_fx": ["fx/fireflies.json"],
    "day_cycle": "time/day_cycle.json",
    "weather": "weather/meadow.json",
    "lights": [
$($lights -join ",`n")
    ]
  },
  "layers": [
$layers
  ]
}
"@
$mapPath = Join-Path $content 'maps\village.json'
Save-Map $mapPath $json
