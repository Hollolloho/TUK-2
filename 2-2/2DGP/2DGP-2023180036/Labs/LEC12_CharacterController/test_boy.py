import unittest
from types import SimpleNamespace
from unittest.mock import patch

from pico2d import SDL_KEYDOWN, SDL_KEYUP, SDL_MOUSEMOTION, SDLK_LEFT, SDLK_RIGHT, SDLK_SPACE

from boy import Boy


class BoyStateTest(unittest.TestCase):
    def setUp(self):
        clock = patch('boy.monotonic', return_value=0)
        self.now = clock.start()
        self.addCleanup(clock.stop)
        image = patch('boy.load_image')
        image.start()
        self.addCleanup(image.stop)
        canvas = patch('boy.get_canvas_width', return_value=800)
        canvas.start()
        self.addCleanup(canvas.stop)
        self.boy = Boy()

    def event(self, event_type, key=None):
        self.boy.handle_event(SimpleNamespace(type=event_type, key=key))

    def test_idle_timeout_and_animation_pause(self):
        self.now.return_value = 4.999
        self.boy.update()
        self.assertEqual((self.boy.state, self.boy.frame), ('IDLE', 1))
        self.now.return_value = 5
        self.boy.update()
        self.assertEqual((self.boy.state, self.boy.frame), ('SLEEP', 1))
        self.now.return_value = 20
        self.boy.update()
        self.assertEqual((self.boy.state, self.boy.frame), ('SLEEP', 1))

    def test_any_event_restarts_idle_timer(self):
        self.now.return_value = 4
        self.boy.handle_event(SimpleNamespace(type=SDL_MOUSEMOTION))
        self.now.return_value = 8.999
        self.boy.update()
        self.assertEqual(self.boy.state, 'IDLE')
        self.now.return_value = 9
        self.boy.update()
        self.assertEqual(self.boy.state, 'SLEEP')

    def test_other_events_do_not_wake_and_run_release_restarts_timer(self):
        self.now.return_value = 5
        self.boy.update()
        self.event(SDL_KEYUP, SDLK_LEFT)
        self.event(SDL_KEYUP, SDLK_SPACE)
        self.event(SDL_KEYDOWN, 97)
        self.assertEqual(self.boy.state, 'SLEEP')
        self.now.return_value = 12
        self.event(SDL_KEYDOWN, SDLK_LEFT)
        self.assertEqual((self.boy.state, self.boy.face_dir), ('RUN', -1))
        self.boy.update()
        self.assertEqual(self.boy.x, 395)
        self.event(SDL_KEYUP, SDLK_LEFT)
        self.assertEqual(self.boy.state, 'IDLE')
        self.now.return_value = 16.999
        self.boy.update()
        self.assertEqual(self.boy.state, 'IDLE')
        self.now.return_value = 17
        self.boy.update()
        self.assertEqual(self.boy.state, 'SLEEP')

    def test_space_wakes_to_idle_and_restarts_timer(self):
        self.now.return_value = 5
        self.boy.update()
        self.assertEqual(self.boy.state, 'SLEEP')
        self.now.return_value = 12
        with patch('builtins.print') as output:
            self.event(SDL_KEYDOWN, SDLK_SPACE)
        output.assert_not_called()
        self.assertEqual((self.boy.state, self.boy.idle_since), ('IDLE', 12))
        self.now.return_value = 16.999
        self.boy.update()
        self.assertEqual(self.boy.state, 'IDLE')
        self.now.return_value = 17
        self.boy.update()
        self.assertEqual(self.boy.state, 'SLEEP')

    def test_space_at_timeout_wakes_before_next_update(self):
        self.now.return_value = 5
        with patch('builtins.print') as output:
            self.event(SDL_KEYDOWN, SDLK_SPACE)
        output.assert_not_called()
        self.assertEqual((self.boy.state, self.boy.idle_since), ('IDLE', 5))

    def test_space_fires_in_facing_direction_and_resumes_idle_or_run(self):
        for state in ('IDLE', 'RUN'):
            for key, direction, label in (
                (SDLK_LEFT, -1, '왼쪽'), (SDLK_RIGHT, 1, '오른쪽'),
            ):
                with self.subTest(state=state, direction=direction):
                    self.boy = Boy()
                    self.event(SDL_KEYDOWN, key)
                    if state == 'IDLE':
                        self.event(SDL_KEYUP, key)
                    self.boy.update()
                    frame, x = self.boy.frame, self.boy.x
                    pressed = self.boy.pressed_directions.copy()
                    with patch('builtins.print') as output:
                        self.event(SDL_KEYUP, SDLK_SPACE)
                        output.assert_not_called()
                        self.event(SDL_KEYDOWN, SDLK_SPACE)
                    output.assert_called_once_with(f'발사: {label}')
                    self.assertEqual((self.boy.state, self.boy.face_dir), (state, direction))
                    self.assertEqual(self.boy.frame, frame)
                    self.assertEqual(self.boy.pressed_directions, pressed)
                    self.boy.update()
                    self.assertEqual(self.boy.x, x + (direction * 5 if state == 'RUN' else 0))

    def test_normal_state_transitions_do_not_fire(self):
        with patch('builtins.print') as output:
            self.event(SDL_KEYDOWN, SDLK_LEFT)
            self.event(SDL_KEYUP, SDLK_LEFT)
            self.now.return_value = 5
            self.boy.update()
            self.event(SDL_KEYDOWN, SDLK_RIGHT)
        output.assert_not_called()

    def test_direction_at_timeout_starts_running_before_next_update(self):
        self.now.return_value = 5
        self.event(SDL_KEYDOWN, SDLK_RIGHT)
        self.assertEqual((self.boy.state, self.boy.face_dir), ('RUN', 1))

    def test_run_moves_and_draws_in_both_directions(self):
        for key, direction, sprite_row in ((SDLK_LEFT, -1, 0), (SDLK_RIGHT, 1, 100)):
            with self.subTest(direction=direction):
                self.boy = Boy()
                self.event(SDL_KEYDOWN, key)
                self.assertEqual((self.boy.state, self.boy.face_dir), ('RUN', direction))
                for _ in range(3):
                    self.boy.update()
                self.assertEqual((self.boy.x, self.boy.frame), (400 + direction * 15, 3))
                self.boy.draw()
                self.boy.image.clip_draw.assert_called_with(300, sprite_row, 100, 100, self.boy.x, 90)
                self.event(SDL_KEYUP, key)
                self.assertEqual(self.boy.state, 'IDLE')

    def test_releasing_running_key_resets_idle_timer(self):
        self.event(SDL_KEYDOWN, SDLK_LEFT)
        self.now.return_value = 20
        self.event(SDL_KEYDOWN, SDLK_RIGHT)
        self.event(SDL_KEYUP, SDLK_RIGHT)
        self.event(SDL_KEYDOWN, SDLK_SPACE)
        self.assertEqual((self.boy.state, self.boy.face_dir), ('RUN', -1))
        self.event(SDL_KEYUP, SDLK_LEFT)
        self.assertEqual((self.boy.state, self.boy.idle_since), ('IDLE', 20))
        self.now.return_value = 24.999
        self.boy.update()
        self.assertEqual(self.boy.state, 'IDLE')
        self.now.return_value = 25
        self.boy.update()
        self.assertEqual(self.boy.state, 'SLEEP')

    def test_opposite_key_changes_direction_immediately(self):
        for first, second, first_dir, second_dir in (
            (SDLK_LEFT, SDLK_RIGHT, -1, 1),
            (SDLK_RIGHT, SDLK_LEFT, 1, -1),
        ):
            with self.subTest(first=first):
                self.now.return_value = 0
                self.boy = Boy()
                self.event(SDL_KEYDOWN, first)
                self.boy.update()
                self.assertEqual(self.boy.x, 400 + 5 * first_dir)
                self.event(SDL_KEYDOWN, second)
                self.assertEqual((self.boy.state, self.boy.face_dir), ('RUN', second_dir))
                self.boy.update()
                self.assertEqual(self.boy.x, 400)
                self.event(SDL_KEYUP, second)
                self.assertEqual((self.boy.state, self.boy.face_dir), ('RUN', first_dir))
                self.boy.update()
                self.assertEqual(self.boy.x, 400 + 5 * first_dir)
                self.now.return_value = 10
                self.event(SDL_KEYUP, first)
                self.assertEqual((self.boy.state, self.boy.idle_since), ('IDLE', 10))

    def test_releasing_inactive_direction_keeps_running(self):
        self.event(SDL_KEYDOWN, SDLK_LEFT)
        self.event(SDL_KEYDOWN, SDLK_RIGHT)
        self.event(SDL_KEYUP, SDLK_LEFT)
        self.assertEqual((self.boy.state, self.boy.face_dir), ('RUN', 1))
        self.boy.update()
        self.assertEqual(self.boy.x, 405)
        self.event(SDL_KEYUP, SDLK_RIGHT)
        self.assertEqual(self.boy.state, 'IDLE')

    def test_run_stays_inside_both_canvas_edges(self):
        self.boy.x = 53
        self.event(SDL_KEYDOWN, SDLK_LEFT)
        for _ in range(5):
            self.boy.update()
        self.assertEqual(self.boy.x, 50)
        self.event(SDL_KEYUP, SDLK_LEFT)
        self.boy.x = 748
        self.event(SDL_KEYDOWN, SDLK_RIGHT)
        for _ in range(5):
            self.boy.update()
        self.assertEqual(self.boy.x, 750)

    def test_sleep_direction_keys_start_running_in_both_directions(self):
        for key, direction in ((SDLK_LEFT, -1), (SDLK_RIGHT, 1)):
            with self.subTest(direction=direction):
                self.now.return_value = 0
                self.boy = Boy()
                self.now.return_value = 5
                self.boy.update()
                self.assertEqual(self.boy.state, 'SLEEP')
                self.event(SDL_KEYDOWN, key)
                self.assertEqual((self.boy.state, self.boy.face_dir), ('RUN', direction))
                self.boy.update()
                self.assertEqual(self.boy.x, 400 + direction * 5)
                self.event(SDL_KEYUP, key)
                self.assertEqual((self.boy.state, self.boy.idle_since), ('IDLE', 5))


if __name__ == '__main__':
    unittest.main()
