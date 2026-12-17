// 메뉴 효과음: 이동·정하기·뒤로 (17c)
// tools/test_content/generate_test_audio.ps1이 이 폴더의 .cs 파일을 모두 함께 컴파일해요.
// C# 5 문법만 써요 (Windows PowerShell 5.1의 컴파일러가 오래됐어요). 한글 때문에 UTF-8 BOM으로 저장해요.
using System;
using System.IO;

public static partial class WindSynth {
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
}
