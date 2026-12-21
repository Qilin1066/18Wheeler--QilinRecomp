// 18 Wheeler's own tests, included by recomp/tests/tests.cpp (whose CHECK they use) before its
// main, which calls test_game: what only this port has. None here: the game's side of the
// Dreamcast layer (game.cpp: the widening, the HUD placement) and its known build are checked by
// wheeler_game_test (wheeler/tests/game_test.cpp), which links game.cpp without the console's
// flash memory these tests lack in a build without the host layer.
void test_game() {}
