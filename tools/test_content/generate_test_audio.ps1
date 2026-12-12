# 이 파일은 무엇을 하나요?
# 시험용 소리(효과음·음악)를 "계산해서" 만드는 스크립트예요. (17c)
# 녹음이나 다른 게임의 소리를 쓰지 않고, 사인파·삼각파 같은 파형을 숫자로 계산해 WAV 파일로 저장해요.
# 그래서 저작권 걱정이 없어요. 17d 이후 더 좋은 소리로 바꿀 수 있어요.
#
# 사용법 (저장소 맨 위 폴더에서):  powershell -NoProfile -File tools\test_content\generate_test_audio.ps1
# 만들어지는 파일 (모두 16비트 모노 WAV):
#   content/audio/sfx/ui_move.wav      메뉴 커서 이동: 짧고 맑은 "틱" (44100 Hz)
#   content/audio/sfx/ui_confirm.wav   정하기: 올라가는 두 음 종소리 (44100 Hz)
#   content/audio/sfx/ui_back.wav      뒤로: 내려가는 두 음 (44100 Hz)
#   content/audio/music/title.wav      타이틀: 잔잔한 단조 화음 + 메아리 아르페지오, 90 BPM 8마디 (22050 Hz)
#   content/audio/music/meadow.wav     초원(필드): 밝은 장조 멜로디 + 뜯는 소리, 112 BPM 8마디 (22050 Hz)
# 음악은 끝과 처음이 이어지게 만들어요: 끝에서 넘친 소리 꼬리를 처음에 더해서(빙 돌려 쓰기) 반복할 때 끊기지 않아요.
# 소리 이름·크기·동시 재생 수는 사람이 고치는 content/audio/sounds.json에 있어요(이 스크립트는 만들지 않아요).
# 계산이 많아서(음악 한 곡에 수십만 번) 계산 부분은 C#으로 써서 PowerShell 안에서 바로 컴파일해요.

$ErrorActionPreference = 'Stop'

$root = Resolve-Path (Join-Path $PSScriptRoot '..\..')
$sfxDir = Join-Path $root 'content\audio\sfx'
$musicDir = Join-Path $root 'content\audio\music'
New-Item -ItemType Directory -Force $sfxDir, $musicDir | Out-Null

# C# 5 문법만 써요 (Windows PowerShell 5.1의 컴파일러가 오래돼서 $"..." 같은 새 문법을 몰라요)
Add-Type -TypeDefinition @'
using System;
using System.IO;

public static class WindSynth {
    // ── 기본 도구 ──────────────────────────────────────────────

    // 미디 음 번호 → 주파수 (69 = 라 440 Hz)
    static double Freq(double midi) { return 440.0 * Math.Pow(2.0, (midi - 69.0) / 12.0); }

    // 삼각파: phase는 "몇 바퀴째인지" (0~1이 한 바퀴)
    static double Tri(double phase) { double p = phase - Math.Floor(phase); return 4.0 * Math.Abs(p - 0.5) - 1.0; }

    // 사각파 (duty: 위에 있는 비율). 거친 소리라 저역 통과로 부드럽게 해서 써요
    static double Square(double phase, double duty) { double p = phase - Math.Floor(phase); return p < duty ? 1.0 : -1.0; }

    // 소리 크기 모양: attack초 동안 커지고, 그 뒤 tau초마다 약 1/3로 줄어요
    static double Env(double t, double attack, double tau) {
        if (t < 0) return 0;
        if (t < attack) return t / attack;
        return Math.Exp(-(t - attack) / tau);
    }

    // 음 하나를 buffer에 더해요. loop가 true면 끝을 넘친 꼬리를 처음으로 돌려 더해요 (끊김 없는 반복)
    // wave: 0 = 사인, 1 = 삼각, 2 = 종(사인 + 배음), 3 = 뜯기(사각파 + 저역 통과)
    static void AddNote(double[] buf, int rate, double start, double length, double midi, double amp,
                        double attack, double tau, int wave, bool loop, double vibrato) {
        double f = Freq(midi);
        double total = length + tau * 5.0;  // 꼬리까지 (거의 0이 될 때까지)
        int n = (int)(total * rate);
        int s0 = (int)(start * rate);
        double lp = 0.0;   // 뜯기용 저역 통과 기억
        double phase = 0.0;
        for (int i = 0; i < n; i++) {
            double t = (double)i / rate;
            // 음 길이가 끝나면 빨리 줄어요 (건반에서 손 뗀 것처럼)
            double env = Env(t, attack, tau) * (t > length ? Math.Exp(-(t - length) / 0.08) : 1.0);
            if (env < 1e-4 && t > attack) break;
            double vib = vibrato > 0 ? 1.0 + vibrato * Math.Sin(2 * Math.PI * 5.0 * Math.Max(0, t - 0.15)) : 1.0;
            phase += f * vib / rate;
            double x;
            if (wave == 0) x = Math.Sin(2 * Math.PI * phase);
            else if (wave == 1) x = Tri(phase);
            else if (wave == 2) x = Math.Sin(2 * Math.PI * phase) + 0.35 * Math.Sin(2 * Math.PI * phase * 2.0) * Math.Exp(-t / 0.05)
                                  + 0.15 * Math.Sin(2 * Math.PI * phase * 3.0) * Math.Exp(-t / 0.03);
            else { lp += 0.18 * (Square(phase, 0.25) - lp); x = lp; }
            int k = s0 + i;
            if (loop) k %= buf.Length;
            else if (k >= buf.Length) break;
            buf[k] += amp * env * x;
        }
    }

    // 메아리: delay초 뒤에 feedback배 크기로 taps번 되풀이 (빙 돌려 써서 반복에도 이어져요)
    static double[] Echo(double[] src, int rate, double delay, double feedback, int taps) {
        double[] dst = (double[])src.Clone();
        int d = (int)(delay * rate);
        double gain = 1.0;
        for (int tap = 1; tap <= taps; tap++) {
            gain *= feedback;
            for (int i = 0; i < src.Length; i++) dst[(i + d * tap) % src.Length] += src[i] * gain;
        }
        return dst;
    }

    // 여러 줄을 더해요
    static void Mix(double[] into, double[] from, double gain) {
        for (int i = 0; i < into.Length; i++) into[i] += from[i] * gain;
    }

    // 16비트 모노 WAV로 저장. 가장 큰 소리가 peak가 되게 크기를 맞춰요 (찢어지는 소리 방지)
    public static void WriteWav(string path, double[] buf, int rate, double peak) {
        double max = 1e-9;
        for (int i = 0; i < buf.Length; i++) max = Math.Max(max, Math.Abs(buf[i]));
        double scale = peak / max;
        using (var w = new BinaryWriter(File.Create(path))) {
            int dataBytes = buf.Length * 2;
            w.Write(new char[] { 'R', 'I', 'F', 'F' }); w.Write(36 + dataBytes);
            w.Write(new char[] { 'W', 'A', 'V', 'E' });
            w.Write(new char[] { 'f', 'm', 't', ' ' }); w.Write(16);
            w.Write((short)1); w.Write((short)1);        // PCM, 모노
            w.Write(rate); w.Write(rate * 2);             // 1초 샘플 수, 1초 바이트 수
            w.Write((short)2); w.Write((short)16);        // 한 샘플 2바이트, 16비트
            w.Write(new char[] { 'd', 'a', 't', 'a' }); w.Write(dataBytes);
            for (int i = 0; i < buf.Length; i++) {
                double v = Math.Max(-1.0, Math.Min(1.0, buf[i] * scale));
                w.Write((short)Math.Round(v * 32767.0));
            }
        }
    }

    // ── 효과음 ────────────────────────────────────────────────

    // 메뉴 이동: 높은 삼각파 "틱" (60 ms)
    public static double[] UiMove(int rate) {
        double[] b = new double[(int)(0.06 * rate)];
        AddNote(b, rate, 0.0, 0.02, 91, 1.0, 0.002, 0.016, 1, false, 0);   // G6
        AddNote(b, rate, 0.0, 0.02, 103, 0.25, 0.001, 0.008, 0, false, 0); // 한 옥타브 위 반짝임
        return b;
    }

    // 정하기: 미 → 시로 올라가는 종소리 (220 ms)
    public static double[] UiConfirm(int rate) {
        double[] b = new double[(int)(0.22 * rate)];
        AddNote(b, rate, 0.00, 0.05, 88, 0.8, 0.002, 0.05, 2, false, 0);  // E6
        AddNote(b, rate, 0.06, 0.08, 95, 1.0, 0.002, 0.07, 2, false, 0);  // B6
        return b;
    }

    // 뒤로: 라 → 미로 내려가는 부드러운 두 음 (180 ms)
    public static double[] UiBack(int rate) {
        double[] b = new double[(int)(0.18 * rate)];
        AddNote(b, rate, 0.00, 0.04, 81, 0.9, 0.003, 0.04, 1, false, 0);  // A5
        AddNote(b, rate, 0.05, 0.06, 76, 0.8, 0.003, 0.05, 1, false, 0);  // E5
        return b;
    }

    // ── 음악 ──────────────────────────────────────────────────

    // 타이틀: 90 BPM, 8마디. 잔잔한 패드 화음 + 메아리 아르페지오 + 낮은음
    public static double[] Title(int rate) {
        double beat = 60.0 / 90.0, bar = beat * 4;
        int[][] chords = {
            new[] { 57, 60, 64, 67 },  // Am7
            new[] { 53, 57, 60, 64 },  // Fmaj7
            new[] { 48, 55, 60, 64 },  // C
            new[] { 55, 59, 62, 67 },  // G
            new[] { 57, 60, 64, 67 },  // Am7
            new[] { 53, 57, 60, 64 },  // Fmaj7
            new[] { 50, 53, 57, 60 },  // Dm7
            new[] { 52, 56, 59, 64 },  // E
        };
        int n = (int)(bar * chords.Length * rate);
        double[] pad = new double[n], arp = new double[n], bass = new double[n];
        int[] pattern = { 0, 1, 2, 3, 2, 1, 2, 3 };
        for (int c = 0; c < chords.Length; c++) {
            double t0 = c * bar;
            foreach (int m in chords[c]) {
                AddNote(pad, rate, t0, bar * 0.95, m, 0.12, 0.45, 2.5, 1, true, 0.004);       // 패드 (살짝 떨림)
                AddNote(pad, rate, t0, bar * 0.95, m + 0.06, 0.06, 0.5, 2.5, 0, true, 0);     // 조금 어긋난 사인 = 넓은 느낌
            }
            for (int e = 0; e < 8; e++) {
                int m = chords[c][pattern[e]] + 12;
                AddNote(arp, rate, t0 + e * beat / 2, beat / 2, m, 0.16, 0.004, 0.35, 2, true, 0);  // 종 아르페지오
            }
            int root = chords[c][0] - 12;
            AddNote(bass, rate, t0, beat * 1.8, root, 0.35, 0.02, 0.9, 0, true, 0);
            AddNote(bass, rate, t0 + beat * 2, beat * 1.8, root, 0.28, 0.02, 0.9, 0, true, 0);
        }
        double[] mix = new double[n];
        Mix(mix, pad, 1.0);
        Mix(mix, Echo(arp, rate, beat * 0.75, 0.35, 3), 1.0);  // 점 8분음표 메아리
        Mix(mix, bass, 1.0);
        return mix;
    }

    // 초원: 112 BPM, 8마디. 밝은 멜로디 + 뜯는 아르페지오 + 통통 튀는 낮은음 + 작은 찰찰 소리
    public static double[] Meadow(int rate) {
        double beat = 60.0 / 112.0, bar = beat * 4;
        int[][] chords = {
            new[] { 48, 52, 55, 60 },  // C
            new[] { 43, 50, 55, 59 },  // G
            new[] { 45, 52, 57, 60 },  // Am
            new[] { 41, 53, 57, 60 },  // F
            new[] { 48, 52, 55, 60 },  // C
            new[] { 43, 50, 55, 59 },  // G
            new[] { 41, 53, 57, 60 },  // F
            new[] { 43, 50, 55, 59 },  // G
        };
        // 멜로디: (시작 박, 길이 박, 미디 음)
        double[][] melody = {
            new[] { 0.0, 1, 76 }, new[] { 1.0, 1, 79 }, new[] { 2.0, 1, 81 }, new[] { 3.0, 1, 79 },
            new[] { 4.0, 2, 74 }, new[] { 6.0, 1, 79 }, new[] { 7.0, 1, 74 },
            new[] { 8.0, 1.5, 72 }, new[] { 9.5, 0.5, 74 }, new[] { 10.0, 2, 76 },
            new[] { 12.0, 1, 72 }, new[] { 13.0, 1, 69 }, new[] { 14.0, 2, 72 },
            new[] { 16.0, 1, 76 }, new[] { 17.0, 1, 79 }, new[] { 18.0, 1, 84 }, new[] { 19.0, 1, 81 },
            new[] { 20.0, 1.5, 79 }, new[] { 21.5, 0.5, 81 }, new[] { 22.0, 2, 79 },
            new[] { 24.0, 1, 77 }, new[] { 25.0, 1, 76 }, new[] { 26.0, 1, 74 }, new[] { 27.0, 1, 72 },
            new[] { 28.0, 3, 74 }, new[] { 31.0, 1, 71 },
        };
        int n = (int)(bar * chords.Length * rate);
        double[] lead = new double[n], pluck = new double[n], bass = new double[n], hat = new double[n];
        int[] pattern = { 1, 2, 3, 2, 1, 2, 3, 2 };
        for (int c = 0; c < chords.Length; c++) {
            double t0 = c * bar;
            for (int e = 0; e < 8; e++) {
                AddNote(pluck, rate, t0 + e * beat / 2, beat / 2, chords[c][pattern[e]] + 12, 0.14, 0.003, 0.18, 3, true, 0);
            }
            int root = chords[c][0];
            for (int q = 0; q < 4; q++) {  // 낮은음: 박마다 근음, 짝수 박은 한 옥타브 위로 통통
                AddNote(bass, rate, t0 + q * beat, beat * 0.8, root - 12 + (q % 2 == 1 ? 12 : 0), 0.3, 0.01, 0.25, 1, true, 0);
            }
        }
        foreach (double[] note in melody) {
            AddNote(lead, rate, note[0] * beat, note[1] * beat * 0.9, note[2], 0.22, 0.01, 0.6, 1, true, 0.006);
        }
        // 찰찰 소리: 엇박마다 아주 짧은 잡음 (정해진 씨앗이라 늘 같은 소리)
        var rng = new Random(17);
        double prev = 0;
        for (int k = 0; k < chords.Length * 8; k++) {
            if (k % 2 == 0) continue;
            int s0 = (int)(k * beat / 2 * rate);
            for (int i = 0; i < (int)(0.04 * rate); i++) {
                double noise = rng.NextDouble() * 2 - 1;
                double high = noise - prev;  // 앞 값을 빼면 높은 소리만 남아요
                prev = noise;
                hat[(s0 + i) % n] += 0.05 * high * Math.Exp(-(double)i / rate / 0.01);
            }
        }
        double[] mix = new double[n];
        Mix(mix, lead, 1.0);
        Mix(mix, Echo(lead, rate, beat * 0.5, 0.25, 2), 0.5);
        Mix(mix, pluck, 1.0);
        Mix(mix, bass, 1.0);
        Mix(mix, hat, 1.0);
        return mix;
    }
}
'@

# 만들고 저장하기 (효과음은 0.7, 음악은 0.8을 가장 큰 크기로)
$sfxRate = 44100
$musicRate = 22050
[WindSynth]::WriteWav((Join-Path $sfxDir 'ui_move.wav'), [WindSynth]::UiMove($sfxRate), $sfxRate, 0.7)
[WindSynth]::WriteWav((Join-Path $sfxDir 'ui_confirm.wav'), [WindSynth]::UiConfirm($sfxRate), $sfxRate, 0.7)
[WindSynth]::WriteWav((Join-Path $sfxDir 'ui_back.wav'), [WindSynth]::UiBack($sfxRate), $sfxRate, 0.7)
[WindSynth]::WriteWav((Join-Path $musicDir 'title.wav'), [WindSynth]::Title($musicRate), $musicRate, 0.8)
[WindSynth]::WriteWav((Join-Path $musicDir 'meadow.wav'), [WindSynth]::Meadow($musicRate), $musicRate, 0.8)

Get-ChildItem $sfxDir, $musicDir -Filter *.wav | ForEach-Object { '{0,-16} {1,8:N0} bytes' -f $_.Name, $_.Length }
