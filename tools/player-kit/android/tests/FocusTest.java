package io.github.qilin1066.wheeler;

public final class FocusTest {
    private static void check(boolean is, String what) { if (!is) throw new AssertionError(what); }

    public static void main(String[] args) {
        Focus focus = new Focus();
        check(!focus.input(), "in front: nothing to tell");
        focus.system(false);
        check(focus.input(), "touched under another window's focus: the game is told");
        check(!focus.input(), "told once");
        focus.system(false);
        check(focus.input(), "and again when another window takes the focus again");
        focus.system(false);
        focus.system(true);
        check(!focus.input(), "the system gave it back itself");
        System.out.println("Focus: a touch or a press puts the game in front again");
    }
}
