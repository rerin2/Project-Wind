// 합성 기본 도구: 파형, 소리 크기 모양, 음·잡음·미끄러지는 음 더하기, 메아리, WAV 저장 (17c, 17d)
// tools/test_content/generate_test_audio.ps1이 이 폴더의 .cs 파일을 모두 함께 컴파일해요.
// C# 5 문법만 써요 (Windows PowerShell 5.1의 컴파일러가 오래됐어요). 한글 때문에 UTF-8 BOM으로 저장해요.
using System;
using System.IO;

public static partial class WindSynth {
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

    // 잡음 덩어리: 하얀 잡음을 "띠 통과 필터"에 통과시켜 f0 Hz 언저리 소리만 남겨요.
    // 가운데 주파수는 f0 → f1로 미끄러져요 (휙 소리는 올라가고, 퍽 소리는 내려가요).
    // q: 클수록 띠가 좁아서 "쉬익"이 더 음처럼 들려요. seed: 같은 씨앗이면 늘 같은 잡음
    // loop가 true면 끝을 넘친 꼬리를 처음으로 돌려 더해요 (음악용)
    static void AddNoise(double[] buf, int rate, double start, double attack, double tau,
                         double f0, double f1, double q, double amp, int seed, bool loop) {
        var rng = new Random(seed);
        double total = attack + tau * 6.0;
        int n = (int)(total * rate);
        int s0 = (int)(start * rate);
        double low = 0.0, band = 0.0;  // 필터 기억 두 칸 (상태 변수 필터)
        for (int i = 0; i < n; i++) {
            double t = (double)i / rate;
            double env = Env(t, attack, tau);
            if (env < 1e-4 && t > attack) break;
            double f = f0 * Math.Pow(f1 / f0, Math.Min(1.0, t / total));
            double fc = 2.0 * Math.Sin(Math.PI * Math.Min(f, rate / 6.0) / rate);  // rate/6 넘으면 필터가 흔들려요
            double x = rng.NextDouble() * 2.0 - 1.0;
            low += fc * band;                    // 낮은 소리 쪽
            double high = x - low - band / q;    // 높은 소리 쪽
            band += fc * high;                   // 가운데 띠 (이걸 써요)
            int k = s0 + i;
            if (loop) k %= buf.Length;
            else if (k >= buf.Length) break;
            buf[k] += amp * env * band;
        }
    }

    // 미끄러지는 음: f0 Hz에서 f1 Hz로 (지수 곡선). 맞는 "퍽"(낮게 떨어짐), 광선 "위잉"(올라감)에 써요
    // wave: 0 = 사인, 1 = 삼각
    static void AddSweep(double[] buf, int rate, double start, double attack, double tau,
                         double f0, double f1, int wave, double amp) {
        double total = attack + tau * 6.0;
        int n = (int)(total * rate);
        int s0 = (int)(start * rate);
        double phase = 0.0;
        for (int i = 0; i < n; i++) {
            double t = (double)i / rate;
            double env = Env(t, attack, tau);
            if (env < 1e-4 && t > attack) break;
            phase += f0 * Math.Pow(f1 / f0, Math.Min(1.0, t / total)) / rate;
            double x = wave == 0 ? Math.Sin(2 * Math.PI * phase) : Tri(phase);
            int k = s0 + i;
            if (k >= buf.Length) break;
            buf[k] += amp * env * x;
        }
    }

    // 효과음 끝 8 ms를 0까지 줄여요 (소리 꼬리가 남은 채 잘리면 "틱" 하고 튀어요). 음악에는 쓰지 않아요(반복이 끊겨요)
    static double[] FadeEnd(double[] b, int rate) {
        int fade = Math.Min(b.Length, (int)(0.008 * rate));
        for (int i = 0; i < fade; i++) b[b.Length - 1 - i] *= (double)i / fade;
        return b;
    }

    // 길이 seconds짜리 빈 소리
    static double[] Silence(int rate, double seconds) { return new double[(int)(seconds * rate)]; }
}
