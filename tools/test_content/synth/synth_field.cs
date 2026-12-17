// 필드 효과음: 발소리·휘두름·맞힘·피격·구르기·몬스터 사라짐·마술 (17d)
// tools/test_content/generate_test_audio.ps1이 이 폴더의 .cs 파일을 모두 함께 컴파일해요.
// C# 5 문법만 써요 (Windows PowerShell 5.1의 컴파일러가 오래됐어요). 한글 때문에 UTF-8 BOM으로 저장해요.
using System;

public static partial class WindSynth {
    // ── 발소리 (17d): 짧고 작게. 크기는 sounds.json에서 더 줄여요 ──────────

    // 풀: 높은 "사각" 두 번
    public static double[] StepGrass(int rate) {
        double[] b = Silence(rate, 0.09);
        AddNoise(b, rate, 0.000, 0.004, 0.018, 2500, 4000, 1.2, 1.0, 11, false);
        AddNoise(b, rate, 0.025, 0.003, 0.012, 3500, 3000, 1.5, 0.5, 12, false);
        return FadeEnd(b, rate);
    }

    // 흙·모래: 낮은 "턱" + 아주 낮은 울림
    public static double[] StepDirt(int rate) {
        double[] b = Silence(rate, 0.08);
        AddNoise(b, rate, 0.0, 0.003, 0.020, 700, 400, 1.0, 1.0, 13, false);
        AddSweep(b, rate, 0.0, 0.002, 0.025, 110, 60, 0, 0.6);
        return FadeEnd(b, rate);
    }

    // 숲 바닥(낙엽): 잘게 바스락 네 번
    public static double[] StepLeaves(int rate) {
        double[] b = Silence(rate, 0.11);
        double[] at = { 0.000, 0.018, 0.037, 0.060 };
        double[] f = { 3000, 4200, 2400, 3600 };
        for (int i = 0; i < at.Length; i++) {
            AddNoise(b, rate, at[i], 0.002, 0.008, f[i], f[i] * 0.8, 2.0, 1.0 - 0.2 * i, 20 + i, false);
        }
        return FadeEnd(b, rate);
    }

    // ── 휘두름 (17d): 무기가 무거울수록 낮고 길게 ─────────────────────

    // 단검: 높고 짧은 "휙"
    public static double[] SwingLight(int rate) {
        double[] b = Silence(rate, 0.14);
        AddNoise(b, rate, 0.0, 0.03, 0.025, 1800, 5000, 2.5, 1.0, 31, false);
        return FadeEnd(b, rate);
    }

    // 장검: 중간 "휘익"
    public static double[] Swing(int rate) {
        double[] b = Silence(rate, 0.22);
        AddNoise(b, rate, 0.0, 0.05, 0.040, 900, 3200, 2.0, 1.0, 32, false);
        return FadeEnd(b, rate);
    }

    // 대검: 낮고 묵직한 "부웅"
    public static double[] SwingHeavy(int rate) {
        double[] b = Silence(rate, 0.34);
        AddNoise(b, rate, 0.0, 0.08, 0.060, 400, 1500, 1.8, 1.0, 33, false);
        AddSweep(b, rate, 0.0, 0.06, 0.070, 140, 80, 0, 0.4);
        return FadeEnd(b, rate);
    }

    // ── 맞힘 (17d) ─────────────────────────────────────────────

    // 보통 맞힘: 낮게 떨어지는 "퍽" + 딱 소리 + 몸통 소리
    public static double[] Hit(int rate) {
        double[] b = Silence(rate, 0.20);
        AddSweep(b, rate, 0.0, 0.002, 0.045, 190, 60, 0, 1.0);
        AddNoise(b, rate, 0.0, 0.001, 0.012, 2600, 1800, 1.5, 0.8, 41, false);
        AddNoise(b, rate, 0.0, 0.002, 0.030, 900, 500, 1.0, 0.4, 42, false);
        return FadeEnd(b, rate);
    }

    // 대검 맞힘: 더 낮고 긴 "쿵"
    public static double[] HitHeavy(int rate) {
        double[] b = Silence(rate, 0.30);
        AddSweep(b, rate, 0.0, 0.002, 0.080, 150, 45, 0, 1.0);
        AddNoise(b, rate, 0.0, 0.001, 0.020, 1600, 900, 1.2, 0.9, 43, false);
        AddNoise(b, rate, 0.0, 0.003, 0.060, 500, 250, 1.0, 0.5, 44, false);
        return FadeEnd(b, rate);
    }

    // 마술 맞힘: 높은 종 두 개 + 반짝 잡음
    public static double[] HitMagic(int rate) {
        double[] b = Silence(rate, 0.30);
        AddNote(b, rate, 0.000, 0.03, 96, 0.6, 0.002, 0.08, 2, false, 0);
        AddNote(b, rate, 0.025, 0.03, 103, 0.4, 0.002, 0.07, 2, false, 0);
        AddNoise(b, rate, 0.0, 0.002, 0.040, 6000, 7000, 3.0, 0.5, 45, false);
        return FadeEnd(b, rate);
    }

    // 치명타: 맞힘 소리 위에 겹치는 쨍한 금속 울림
    public static double[] HitCrit(int rate) {
        double[] b = Silence(rate, 0.35);
        AddNote(b, rate, 0.00, 0.04, 100, 0.8, 0.001, 0.12, 2, false, 0);
        AddNote(b, rate, 0.00, 0.04, 107, 0.5, 0.001, 0.10, 2, false, 0);
        AddNote(b, rate, 0.03, 0.03, 112, 0.3, 0.001, 0.06, 2, false, 0);
        AddNoise(b, rate, 0.0, 0.001, 0.008, 4000, 3000, 1.5, 0.6, 46, false);
        return FadeEnd(b, rate);
    }

    // ── 주인공·몬스터·구르기 (17d) ──────────────────────────────────

    // 주인공이 맞음: "퍽" + 내려가는 짧은 음 (아야)
    public static double[] HeroHurt(int rate) {
        double[] b = Silence(rate, 0.30);
        AddSweep(b, rate, 0.00, 0.002, 0.060, 160, 55, 0, 1.0);
        AddSweep(b, rate, 0.01, 0.010, 0.080, 520, 330, 1, 0.45);
        AddNoise(b, rate, 0.00, 0.001, 0.020, 1200, 700, 1.0, 0.6, 51, false);
        return FadeEnd(b, rate);
    }

    // 구르기: 낮은 "후욱" + 옷 스치는 소리
    public static double[] Dodge(int rate) {
        double[] b = Silence(rate, 0.25);
        AddNoise(b, rate, 0.00, 0.06, 0.060, 350, 1100, 1.5, 1.0, 52, false);
        AddNoise(b, rate, 0.03, 0.02, 0.050, 2500, 2000, 1.0, 0.3, 53, false);
        return FadeEnd(b, rate);
    }

    // 몬스터가 사라짐: 올라가는 "퐁" 잡음 + 올라가는 종 네 개
    public static double[] MonsterVanish(int rate) {
        double[] b = Silence(rate, 0.60);
        AddNoise(b, rate, 0.0, 0.01, 0.150, 700, 5000, 2.0, 0.7, 54, false);
        int[] notes = { 84, 88, 91, 96 };
        for (int i = 0; i < notes.Length; i++) {
            AddNote(b, rate, 0.05 * i, 0.04, notes[i], 0.35, 0.002, 0.12, 2, false, 0);
        }
        return FadeEnd(b, rate);
    }

    // ── 마술 (17d) ─────────────────────────────────────────────

    // 별빛 조각류: 올라가는 종 세 개 + 반짝임
    public static double[] SpellStar(int rate) {
        double[] b = Silence(rate, 0.35);
        AddNote(b, rate, 0.00, 0.03, 91, 0.6, 0.002, 0.09, 2, false, 0);
        AddNote(b, rate, 0.04, 0.03, 98, 0.5, 0.002, 0.09, 2, false, 0);
        AddNote(b, rate, 0.08, 0.03, 103, 0.4, 0.002, 0.09, 2, false, 0);
        AddNoise(b, rate, 0.0, 0.01, 0.080, 6500, 7000, 4.0, 0.35, 61, false);
        return FadeEnd(b, rate);
    }

    // 달빛 칼날: 맑은 "쉬익" + 올라가는 사인
    public static double[] SpellMoon(int rate) {
        double[] b = Silence(rate, 0.35);
        AddNoise(b, rate, 0.0, 0.05, 0.070, 1200, 5000, 3.0, 1.0, 62, false);
        AddSweep(b, rate, 0.0, 0.02, 0.100, 660, 1320, 0, 0.35);
        return FadeEnd(b, rate);
    }

    // 혜성 광선: 쏘기 시작할 때 올라가는 "위이잉"
    public static double[] SpellBeam(int rate) {
        double[] b = Silence(rate, 0.55);
        AddSweep(b, rate, 0.0, 0.05, 0.180, 180, 900, 1, 0.6);
        AddSweep(b, rate, 0.0, 0.05, 0.180, 182, 905, 0, 0.4);   // 살짝 어긋나서 넓게 들려요
        AddNoise(b, rate, 0.0, 0.08, 0.150, 2000, 6000, 2.0, 0.4, 63, false);
        return FadeEnd(b, rate);
    }
}
