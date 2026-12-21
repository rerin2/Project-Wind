# 이 파일은 무엇을 하나요?
# 시험용 소리(효과음·음악)를 "계산해서" 만드는 스크립트예요. (17c, 17d, 18a)
# 녹음이나 다른 게임의 소리를 쓰지 않고, 사인파·삼각파·잡음 같은 파형을 숫자로 계산해 WAV 파일로 저장해요.
# 그래서 저작권 걱정이 없어요. 나중에 더 좋은 소리로 바꿀 수 있어요.
#
# 사용법 (저장소 맨 위 폴더에서):  powershell -NoProfile -File tools\test_content\generate_test_audio.ps1
# 계산 코드는 tools/test_content/synth/*.cs에 있어요 (C#, 이 스크립트가 함께 컴파일해요):
#   synth_core.cs   기본 도구 (파형, 음·잡음 더하기, 메아리, WAV 저장)
#   synth_ui.cs     메뉴: ui_move, ui_confirm, ui_back
#   synth_field.cs  필드: 발소리 3, 휘두름 3, 맞힘 4, 피격·구르기·몬스터 사라짐, 마술 3
#   synth_music.cs  음악: title, meadow, forest, cave
#   synth_boss.cs   보스 (19c): 음악 boss, 포효 boss_roar, 수정 기둥 crystal_burst (19d)
#   synth_village.cs 마을 (18a): 음악 village, 대화 글자 소리 ui_talk, 상점 거래 소리 ui_trade (18b), 퀘스트 소리 ui_quest (18c)
# 효과음은 44100 Hz, 음악은 22050 Hz, 모두 16비트 모노 WAV예요.
# 음악은 끝과 처음이 이어지게 만들어요: 끝에서 넘친 소리 꼬리를 처음에 더해서(빙 돌려 쓰기) 반복할 때 끊기지 않아요.
# 소리 이름·크기·동시 재생 수는 사람이 고치는 content/audio/sounds.json에 있어요(이 스크립트는 만들지 않아요).

$ErrorActionPreference = 'Stop'

$root = Resolve-Path (Join-Path $PSScriptRoot '..\..')
$sfxDir = Join-Path $root 'content\audio\sfx'
$musicDir = Join-Path $root 'content\audio\music'
New-Item -ItemType Directory -Force $sfxDir, $musicDir | Out-Null

# synth 폴더의 C# 파일을 한 번에 컴파일해요 (나눠 쓴 partial class WindSynth)
$sources = (Get-ChildItem (Join-Path $PSScriptRoot 'synth') -Filter *.cs | Sort-Object Name).FullName
Add-Type -Path $sources

$sfxRate = 44100
$musicRate = 22050

# 효과음: (파일 이름, 계산 함수). 가장 큰 소리를 0.7로 맞춰요 (실제 크기는 sounds.json의 volume)
$effects = @(
    @('ui_move', 'UiMove'), @('ui_confirm', 'UiConfirm'), @('ui_back', 'UiBack'), @('ui_talk', 'UiTalk'), @('ui_trade', 'UiTrade'), @('ui_quest', 'UiQuest'),
    @('step_grass', 'StepGrass'), @('step_dirt', 'StepDirt'), @('step_leaves', 'StepLeaves'),
    @('swing_light', 'SwingLight'), @('swing', 'Swing'), @('swing_heavy', 'SwingHeavy'),
    @('hit', 'Hit'), @('hit_heavy', 'HitHeavy'), @('hit_magic', 'HitMagic'), @('hit_crit', 'HitCrit'),
    @('hero_hurt', 'HeroHurt'), @('dodge', 'Dodge'), @('monster_vanish', 'MonsterVanish'),
    @('spell_star', 'SpellStar'), @('spell_moon', 'SpellMoon'), @('spell_beam', 'SpellBeam'),
    @('boss_roar', 'BossRoar'), @('crystal_burst', 'CrystalBurst')
)
foreach ($e in $effects) {
    $samples = [WindSynth]::($e[1]).Invoke($sfxRate)
    [WindSynth]::WriteWav((Join-Path $sfxDir ($e[0] + '.wav')), $samples, $sfxRate, 0.7)
}

# 음악: 가장 큰 소리를 0.8로
$songs = @(@('title', 'Title'), @('meadow', 'Meadow'), @('forest', 'Forest'), @('cave', 'Cave'), @('village', 'Village'), @('boss', 'Boss'))
foreach ($s in $songs) {
    $samples = [WindSynth]::($s[1]).Invoke($musicRate)
    [WindSynth]::WriteWav((Join-Path $musicDir ($s[0] + '.wav')), $samples, $musicRate, 0.8)
}

Get-ChildItem $sfxDir, $musicDir -Filter *.wav | ForEach-Object { '{0,-20} {1,9:N0} bytes' -f $_.Name, $_.Length }
