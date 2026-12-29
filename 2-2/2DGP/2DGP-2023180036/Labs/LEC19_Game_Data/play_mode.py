from time import monotonic

from pico2d import *
import game_world
import game_framework
import common


save_font = None
save_message = ''
save_message_until = 0.0


def handle_events():
    global save_message, save_message_until
    event_list = get_events()
    for event in event_list:
        if event.type == SDL_QUIT:
            game_framework.quit()
            return
        elif event.type == SDL_KEYDOWN and event.key == SDLK_ESCAPE:
            game_framework.quit()
        elif event.type == SDL_KEYDOWN and event.key == SDLK_s:
            try:
                game_world.save()
                save_message = 'Game saved'
            except OSError as error:
                print(f'Could not save game: {error}')
                save_message = 'Save failed'
            save_message_until = monotonic() + 3.0
        else:
            common.boy.handle_event(event)


def init():
    global save_font, save_message_until
    save_font = load_font('ENCR10B.TTF', 24)
    save_message_until = 0.0


def pause():
    common.boy.pause()


def resume():
    pass


def finish():
    global save_font
    save_font = None
    game_world.clear()
    common.boy = None


def update():
    game_world.update()
    game_world.handle_collisions()  # 모든 객체를 움직인 다음 충돌을 검사한다.


def render():
    clear_canvas()
    game_world.render()
    if monotonic() < save_message_until:
        y = get_canvas_height() - 32
        save_font.draw(26, y - 2, save_message, (0, 0, 0))
        save_font.draw(24, y, save_message, (255, 255, 255))
    update_canvas()
