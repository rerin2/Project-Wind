// 마을 (18a): 마을 음악 village, 대화 소리 ui_talk, 상점 거래 소리 ui_trade (18b), 퀘스트 소리 ui_quest (18c)
// tools/test_content/generate_test_audio.ps1이 이 폴더의 .cs 파일을 모두 함께 컴파일해요.
// C# 5 문법만 써요 (Windows PowerShell 5.1의 컴파일러가 오래됐어요). 한글 때문에 UTF-8 BOM으로 저장해요.
using System;
using System.IO;

public static partial class WindSynth {
    // 대화 글자 소리: 아주 짧고 둥근 "톡" (45 ms). 글자가 나오는 동안 몇 글자마다 한 번 나요
    public static double[] UiTalk(int rate) {
        double[] b = new double[(int)(0.045 * rate)];
        AddNote(b, rate, 0.0, 0.018, 79, 1.0, 0.003, 0.012, 1, false, 0);   // G5 삼각파
        AddNote(b, rate, 0.0, 0.018, 86, 0.3, 0.002, 0.008, 0, false, 0);   // 5도 위를 살짝
        return b;
    }

    // 상점 거래 (18b): 룬 두 알이 부딪치는 "짤랑" (0.4초). 밝은 두 음이 겹쳐 올라가요
    public static double[] UiTrade(int rate) {
        double[] b = new double[(int)(0.4 * rate)];
        AddNote(b, rate, 0.0, 0.05, 88, 0.8, 0.002, 0.10, 2, false, 0);    // E6
        AddNote(b, rate, 0.07, 0.06, 93, 1.0, 0.002, 0.16, 2, false, 0);   // A6
        AddNote(b, rate, 0.07, 0.06, 100, 0.25, 0.002, 0.09, 0, false, 0); // 반짝이는 윗소리
        return b;
    }

    // 퀘스트를 이룸·보상 (18c): 도-미-솔-높은 도로 올라가는 짧은 팡파르 (0.9초)
    public static double[] UiQuest(int rate) {
        double[] b = new double[(int)(0.9 * rate)];
        int[] notes = { 72, 76, 79, 84 };                                   // C5 E5 G5 C6
        for (int i = 0; i < notes.Length; i++) {
            double length = i == 3 ? 0.30 : 0.08;                           // 마지막 음만 길게
            AddNote(b, rate, i * 0.09, length, notes[i], 0.7, 0.004, 0.22, 2, false, 0);
        }
        AddNote(b, rate, 0.27, 0.25, 76, 0.35, 0.01, 0.25, 0, false, 0);    // 아래에 받쳐 주는 미
        return b;
    }

    // 마을: 92 BPM 왈츠(3박자), 16마디, 바 장조. 쿵-짝-짝 반주 + 오르골 멜로디 + 따뜻한 패드
    public static double[] Village(int rate) {
        double beat = 60.0 / 92.0, bar = beat * 3;
        int[][] chords = {
            new[] { 41, 57, 60, 65 },  // F
            new[] { 40, 55, 60, 64 },  // C/E
            new[] { 38, 57, 62, 65 },  // Dm
            new[] { 45, 57, 60, 64 },  // Am
            new[] { 46, 58, 62, 65 },  // Bb
            new[] { 45, 57, 60, 65 },  // F/A
            new[] { 43, 58, 62, 67 },  // Gm
            new[] { 36, 58, 60, 64 },  // C7
        };
        // 멜로디: (시작 박, 길이 박, 미디 음). 앞 8마디와 조금 다르게 되풀이하는 뒤 8마디
        double[][] melody = {
            new[] { 0.0, 2, 72 }, new[] { 2.0, 1, 77 }, new[] { 3.0, 2, 76 }, new[] { 5.0, 1, 72 },
            new[] { 6.0, 1, 74 }, new[] { 7.0, 1, 77 }, new[] { 8.0, 1, 81 }, new[] { 9.0, 3, 79 },
            new[] { 12.0, 2, 82 }, new[] { 14.0, 1, 81 }, new[] { 15.0, 1, 79 }, new[] { 16.0, 1, 77 }, new[] { 17.0, 1, 72 },
            new[] { 18.0, 1.5, 74 }, new[] { 19.5, 0.5, 76 }, new[] { 20.0, 1, 77 }, new[] { 21.0, 3, 76 },
            new[] { 24.0, 2, 72 }, new[] { 26.0, 1, 77 }, new[] { 27.0, 2, 79 }, new[] { 29.0, 1, 76 },
            new[] { 30.0, 1, 77 }, new[] { 31.0, 1, 81 }, new[] { 32.0, 1, 84 }, new[] { 33.0, 3, 84 },
            new[] { 36.0, 1, 86 }, new[] { 37.0, 1, 84 }, new[] { 38.0, 1, 82 }, new[] { 39.0, 2, 81 }, new[] { 41.0, 1, 77 },
            new[] { 42.0, 1, 79 }, new[] { 43.0, 1, 77 }, new[] { 44.0, 1, 76 }, new[] { 45.0, 3, 77 },
        };
        int bars = chords.Length * 2;
        int n = (int)(bar * bars * rate);
        double[] pad = new double[n], strum = new double[n], bass = new double[n], bell = new double[n];
        for (int c = 0; c < bars; c++) {
            // 마지막 마디는 F로 돌아와 처음과 자연스럽게 이어져요
            int[] chord = c == bars - 1 ? chords[0] : chords[c % chords.Length];
            double t0 = c * bar;
            AddNote(bass, rate, t0, beat * 1.4, chord[0], 0.34, 0.015, 0.5, 1, true, 0);          // 쿵
            for (int i = 1; i < chord.Length; i++) {
                AddNote(pad, rate, t0, bar * 0.95, chord[i], 0.05, 0.35, 2.0, 1, true, 0.003);    // 얇은 패드
                AddNote(strum, rate, t0 + beat + i * 0.012, beat * 0.5, chord[i], 0.10, 0.004, 0.16, 3, true, 0);      // 짝 (살짝 훑기)
                AddNote(strum, rate, t0 + beat * 2 + i * 0.012, beat * 0.5, chord[i], 0.08, 0.004, 0.16, 3, true, 0);  // 짝
            }
        }
        foreach (double[] note in melody) {
            AddNote(bell, rate, note[0] * beat, note[1] * beat * 0.9, note[2], 0.2, 0.004, 0.55, 2, true, 0);      // 오르골
            AddNote(bell, rate, note[0] * beat, note[1] * beat * 0.9, note[2] - 12, 0.08, 0.03, 0.7, 0, true, 0);  // 아래에서 받쳐 주는 소리
        }
        double[] mix = new double[n];
        Mix(mix, pad, 1.0);
        Mix(mix, strum, 1.0);
        Mix(mix, bass, 1.0);
        Mix(mix, bell, 1.0);
        Mix(mix, Echo(bell, rate, beat * 0.75, 0.3, 3), 0.45);
        return mix;
    }
}
