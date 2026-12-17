// 음악: 타이틀·초원 (17c), 숲·동굴 (17d)
// tools/test_content/generate_test_audio.ps1이 이 폴더의 .cs 파일을 모두 함께 컴파일해요.
// C# 5 문법만 써요 (Windows PowerShell 5.1의 컴파일러가 오래됐어요). 한글 때문에 UTF-8 BOM으로 저장해요.
using System;
using System.IO;

public static partial class WindSynth {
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


    // 숲 (17d): 84 BPM, 8마디, 레 도리안. 신비로운 패드 + 메아리 하프 + 드문드문 피리 + 나무 딱 소리
    public static double[] Forest(int rate) {
        double beat = 60.0 / 84.0, bar = beat * 4;
        int[][] chords = {
            new[] { 50, 57, 60, 65 },  // Dm7
            new[] { 48, 55, 60, 64 },  // C
            new[] { 46, 53, 57, 62 },  // Bbmaj7
            new[] { 48, 55, 60, 64 },  // C
            new[] { 50, 57, 60, 65 },  // Dm7
            new[] { 45, 52, 55, 60 },  // Am7
            new[] { 46, 53, 57, 62 },  // Bbmaj7
            new[] { 52, 55, 60, 64 },  // C/E
        };
        // 피리: (시작 박, 길이 박, 미디 음). 쉬는 곳이 많아요
        double[][] flute = {
            new[] { 0.0, 2, 74 }, new[] { 2.0, 1, 77 }, new[] { 3.0, 1, 76 }, new[] { 4.0, 3, 72 },
            new[] { 8.0, 1.5, 74 }, new[] { 9.5, 0.5, 76 }, new[] { 10.0, 1, 77 }, new[] { 11.0, 1, 79 },
            new[] { 12.0, 4, 81 },
            new[] { 16.0, 2, 81 }, new[] { 18.0, 1, 79 }, new[] { 19.0, 1, 77 }, new[] { 20.0, 3, 76 },
            new[] { 23.0, 1, 72 }, new[] { 24.0, 1.5, 74 }, new[] { 25.5, 0.5, 72 }, new[] { 26.0, 2, 69 },
            new[] { 28.0, 4, 74 },
        };
        int n = (int)(bar * chords.Length * rate);
        double[] pad = new double[n], harp = new double[n], lead = new double[n], wood = new double[n];
        int[] pattern = { 0, 1, 2, 3, 2, 3, 1, 2 };
        for (int c = 0; c < chords.Length; c++) {
            double t0 = c * bar;
            foreach (int m in chords[c]) {
                AddNote(pad, rate, t0, bar * 0.95, m, 0.09, 0.6, 2.5, 1, true, 0.005);
            }
            for (int e = 0; e < 8; e++) {
                AddNote(harp, rate, t0 + e * beat / 2, beat / 2, chords[c][pattern[e]] + 12, 0.12, 0.003, 0.30, 3, true, 0);
            }
            AddNote(pad, rate, t0, bar * 0.9, chords[c][0] - 12, 0.22, 0.05, 1.5, 0, true, 0);  // 낮은음
            // 나무 딱: 2·4박에 아주 짧게 (씨앗이 박마다 달라서 조금씩 다른 소리)
            AddNoise(wood, rate, t0 + beat, 0.001, 0.012, 1400, 1100, 4.0, 0.25, 70 + c, true);
            AddNoise(wood, rate, t0 + beat * 3, 0.001, 0.012, 1600, 1300, 4.0, 0.18, 80 + c, true);
        }
        foreach (double[] note in flute) {
            AddNote(lead, rate, note[0] * beat, note[1] * beat * 0.92, note[2], 0.2, 0.06, 0.9, 0, true, 0.008);
        }
        double[] mix = new double[n];
        Mix(mix, pad, 1.0);
        Mix(mix, Echo(harp, rate, beat * 0.75, 0.4, 3), 1.0);  // 점 8분음표 메아리
        Mix(mix, lead, 1.0);
        Mix(mix, Echo(lead, rate, beat, 0.3, 2), 0.4);
        Mix(mix, wood, 1.0);
        return mix;
    }

    // 동굴 (17d): 66 BPM, 8마디, 라 단조. 낮은 웅웅 소리 + 긴 메아리 종 + 물방울
    public static double[] Cave(int rate) {
        double beat = 60.0 / 66.0, bar = beat * 4;
        int[][] chords = {
            new[] { 45, 52, 57, 60 },  // Am
            new[] { 41, 48, 57, 60 },  // F
            new[] { 38, 50, 53, 57 },  // Dm
            new[] { 40, 52, 56, 59 },  // E
            new[] { 45, 52, 57, 60 },  // Am
            new[] { 41, 48, 57, 60 },  // F
            new[] { 38, 50, 53, 57 },  // Dm
            new[] { 40, 52, 56, 59 },  // E
        };
        // 종: (시작 박, 미디 음). 드문드문, 메아리가 길게 남아요
        double[][] bells = {
            new[] { 0.0, 81 }, new[] { 3.0, 76 }, new[] { 6.0, 79 }, new[] { 10.0, 77 }, new[] { 13.0, 74 },
            new[] { 16.0, 81 }, new[] { 19.0, 84 }, new[] { 22.0, 83 }, new[] { 26.0, 80 }, new[] { 29.0, 76 },
        };
        int n = (int)(bar * chords.Length * rate);
        double[] drone = new double[n], pad = new double[n], bell = new double[n], drip = new double[n];
        for (int c = 0; c < chords.Length; c++) {
            double t0 = c * bar;
            AddNote(drone, rate, t0, bar, 33, 0.30, 0.8, 3.0, 0, true, 0.002);    // 라 (아주 낮게)
            AddNote(drone, rate, t0, bar, 40, 0.14, 0.8, 3.0, 0, true, 0.002);    // 미 (5도 위)
            foreach (int m in chords[c]) {
                AddNote(pad, rate, t0, bar * 0.95, m, 0.06, 1.0, 3.0, 1, true, 0.004);
            }
        }
        foreach (double[] note in bells) {
            AddNote(bell, rate, note[0] * beat, beat * 0.5, note[1], 0.22, 0.003, 0.8, 2, true, 0);
        }
        // 물방울: 정해진 씨앗으로 고른 자리에 "톡" (높은 데서 빠르게 내려가는 짧은 음)
        var rng = new Random(23);
        for (int k = 0; k < 14; k++) {
            double at = rng.NextDouble() * (n - rate * 0.1) / rate;
            double hz = 1400 + rng.NextDouble() * 900;
            AddSweep(drip, rate, at, 0.001, 0.012, hz, hz * 0.55, 0, 0.12 + 0.08 * rng.NextDouble());
        }
        double[] mix = new double[n];
        Mix(mix, drone, 1.0);
        Mix(mix, pad, 1.0);
        Mix(mix, Echo(bell, rate, beat * 1.5, 0.45, 4), 1.0);
        Mix(mix, Echo(drip, rate, beat * 0.66, 0.35, 3), 1.0);
        return mix;
    }
}
