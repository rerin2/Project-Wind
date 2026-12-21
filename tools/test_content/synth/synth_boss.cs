// 이 파일은 무엇을 하나요?
// 보스 싸움 소리 (19c): 음악 boss, 효과음 boss_roar. 숫자로 계산해서 만들어요 (synth_core.cs 도구를 써요).
using System;

public static partial class WindSynth {
    // 보스 곡: 132 BPM, 라단조 쪽 어두운 8마디 반복. 튕기는 베이스, 북(쿵·탁·칫), 낮은 화음, 수정 종 메아리.
    public static double[] Boss(int rate) {
        double beat = 60.0 / 132.0, bar = beat * 4, eighth = beat / 2;
        // 마디마다 (베이스 뿌리음, 화음). 마지막 마디 A장조(도#)로 긴장을 주고 처음으로 돌아가요
        int[] roots = { 38, 34, 36, 33, 38, 43, 34, 33 };  // D Bb C A D G Bb A
        int[][] chords = {
            new[] { 50, 53, 57 }, new[] { 46, 50, 53 }, new[] { 48, 52, 55 }, new[] { 45, 49, 52 },
            new[] { 50, 53, 57 }, new[] { 43, 46, 50 }, new[] { 46, 50, 53 }, new[] { 45, 49, 52 },
        };
        // 위쪽 선율 (시작 8분음표 번호, 미디 음, 길이 8분음표 수): 짧고 날카로운 동기를 되풀이
        double[][] lead = {
            new[] { 0.0, 74, 2 }, new[] { 3.0, 77, 1 }, new[] { 4.0, 76, 2 }, new[] { 6.0, 74, 2 },
            new[] { 8.0, 70, 3 }, new[] { 12.0, 69, 4 },
            new[] { 16.0, 72, 2 }, new[] { 19.0, 76, 1 }, new[] { 20.0, 74, 2 }, new[] { 22.0, 72, 2 },
            new[] { 24.0, 73, 6 },
            new[] { 32.0, 74, 2 }, new[] { 35.0, 77, 1 }, new[] { 36.0, 81, 2 }, new[] { 38.0, 79, 2 },
            new[] { 40.0, 77, 3 }, new[] { 44.0, 74, 4 },
            new[] { 48.0, 77, 2 }, new[] { 51.0, 76, 1 }, new[] { 52.0, 74, 2 }, new[] { 54.0, 73, 2 },
            new[] { 56.0, 76, 6 },
        };
        int n = (int)(bar * roots.Length * rate);
        double[] bass = new double[n], pad = new double[n], drums = new double[n], tune = new double[n], bell = new double[n];
        for (int c = 0; c < roots.Length; c++) {
            double t0 = c * bar;
            for (int e = 0; e < 8; e++) {  // 튕기는 8분음표 베이스: 뿌리, 가끔 옥타브 위
                int m = roots[c] + (e % 4 == 3 ? 12 : 0);
                AddNote(bass, rate, t0 + e * eighth, eighth * 0.8, m, 0.30, 0.003, 0.12, 3, true, 0);
            }
            foreach (int m in chords[c]) AddNote(pad, rate, t0, bar * 0.95, m, 0.05, 0.3, 1.5, 1, true, 0.003);
            AddNote(bell, rate, t0, beat, roots[c] + 48, 0.10, 0.002, 0.5, 2, true, 0);  // 마디 첫 박 수정 종
            for (int b = 0; b < 4; b++) {
                double at = t0 + b * beat;
                // 쿵: 1·3박과 4박 뒤 8분음표
                if (b % 2 == 0) AddSweep(drums, rate, at, 0.002, 0.07, 150, 45, 0, 0.55);
                if (b == 3) AddSweep(drums, rate, at + eighth, 0.002, 0.06, 140, 45, 0, 0.35);
                // 탁: 2·4박 (띠 잡음)
                if (b % 2 == 1) AddNoise(drums, rate, at, 0.001, 0.06, 1800, 1100, 1.2, 0.45, 300 + c * 4 + b, true);
                // 칫: 8분음표마다 (높은 띠 잡음, 아주 짧게)
                AddNoise(drums, rate, at, 0.001, 0.012, 3400, 3400, 2.0, 0.10, 500 + c * 8 + b * 2, true);
                AddNoise(drums, rate, at + eighth, 0.001, 0.010, 3400, 3400, 2.0, 0.07, 501 + c * 8 + b * 2, true);
            }
        }
        foreach (double[] note in lead) {
            AddNote(tune, rate, note[0] * eighth, note[2] * eighth * 0.9, note[1], 0.10, 0.01, 0.4, 1, true, 0.004);
        }
        double[] mix = new double[n];
        Mix(mix, bass, 1.0);
        Mix(mix, pad, 1.0);
        Mix(mix, drums, 1.0);
        Mix(mix, Echo(tune, rate, beat * 0.75, 0.3, 3), 1.0);
        Mix(mix, Echo(bell, rate, beat * 1.5, 0.45, 4), 1.0);
        return mix;
    }

    // 포효: 떨리는 낮은 으르렁 + 내려가는 울림 + 수정이 울리는 높은 종 세 개 (약 1.5초)
    public static double[] BossRoar(int rate) {
        double[] growl = Silence(rate, 1.5);
        AddNoise(growl, rate, 0.0, 0.12, 0.35, 420, 140, 1.5, 0.9, 71, false);  // 으르렁 몸통
        AddNoise(growl, rate, 0.02, 0.05, 0.25, 900, 300, 3.0, 0.35, 72, false);  // 거친 목소리
        for (int i = 0; i < growl.Length; i++) {  // 빠르게 떨리게 (초당 26번)
            double t = (double)i / rate;
            growl[i] *= 0.7 + 0.3 * Math.Sin(2 * Math.PI * 26.0 * t);
        }
        double[] b = Silence(rate, 1.5);
        Mix(b, growl, 1.0);
        AddSweep(b, rate, 0.0, 0.1, 0.3, 140, 60, 1, 0.5);  // 낮게 내려가는 울림
        AddNote(b, rate, 0.15, 0.6, 88, 0.12, 0.002, 0.5, 2, false, 0);  // 수정 종 (높은 미·라·도)
        AddNote(b, rate, 0.22, 0.6, 93, 0.10, 0.002, 0.45, 2, false, 0);
        AddNote(b, rate, 0.30, 0.6, 96, 0.08, 0.002, 0.4, 2, false, 0);
        return FadeEnd(b, rate);
    }

    // 수정 기둥이 땅을 뚫고 솟는 소리 (19d): 짧은 쿵 + 바스러지는 소리 + 높은 수정 울림
    public static double[] CrystalBurst(int rate) {
        double[] b = Silence(rate, 0.7);
        AddSweep(b, rate, 0.0, 0.004, 0.06, 160, 50, 1, 0.8);                     // 땅이 쿵
        AddNoise(b, rate, 0.0, 0.003, 0.07, 2400, 900, 1.5, 0.45, 81, false);     // 바위가 바스러짐
        AddNoise(b, rate, 0.02, 0.01, 0.12, 5200, 3000, 4.0, 0.2, 82, false);     // 수정 조각이 쨍
        AddNote(b, rate, 0.03, 0.5, 91, 0.12, 0.002, 0.18, 2, false, 0);          // 높은 수정 울림 (솔)
        AddNote(b, rate, 0.05, 0.5, 98, 0.08, 0.002, 0.15, 2, false, 0);          // 한 옥타브 위 레
        return FadeEnd(b, rate);
    }
}
