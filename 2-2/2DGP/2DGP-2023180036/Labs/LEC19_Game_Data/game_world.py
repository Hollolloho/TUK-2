import base64
import json
import pickle
from io import BytesIO
from pathlib import Path
from tempfile import TemporaryDirectory

import common


SAVE_FILE = Path(__file__).with_name('game_save.json')

world = [[], [], []]  # 0: 배경, 1: 오브젝트, 2: UI

# 충돌 그룹: { 'a:b' : [ [a 그룹 객체들], [b 그룹 객체들] ] }
collision_pairs = {}


def add_object(o, depth=1):
    world[depth].append(o)


def add_objects(ol, depth=1):
    world[depth] += ol


def remove_collision_object(o):
    for pairs in collision_pairs.values():
        if o in pairs[0]:
            pairs[0].remove(o)
        if o in pairs[1]:
            pairs[1].remove(o)


def remove_object(o):
    for layer in world:
        if o in layer:
            layer.remove(o)
            remove_collision_object(o)  # 월드에서 지우면 충돌 그룹에서도 지운다.
            return


def update():
    for layer in world:
        for o in layer[:]:
            o.update()


def render():
    for layer in world:
        for o in layer[:]:
            o.draw()


def clear():
    for layer in world:
        layer.clear()
    collision_pairs.clear()


def set_up(ground, boy, balls, zombies):
    clear()
    add_object(ground, 0)
    add_objects(balls, 1)
    common.boy = boy
    add_object(boy, 1)
    add_objects(zombies, 1)

    add_collision_pair('boy:ball', boy, None)
    for zombie in zombies:
        add_collision_pair('zombie:ball', zombie, None)
    for ball in balls:
        add_collision_pair('boy:ball', None, ball)
        add_collision_pair('zombie:ball', None, ball)


def save():
    # 한 번에 직렬화하면 월드와 충돌 그룹에서 공유하는 객체의 참조가 보존된다.
    state = {'world': world, 'collision_pairs': collision_pairs, 'boy': common.boy}
    # pickle 바이트를 Base64 문자열로 바꿔 JSON에 담는다.
    payload = pickle.dumps(state, protocol=pickle.HIGHEST_PROTOCOL)
    document = {'version': 2, 'pickle_base64': base64.b64encode(payload).decode('ascii')}

    # 새 파일이 모두 기록된 뒤에 기존 세이브를 교체한다.
    with TemporaryDirectory(dir=SAVE_FILE.parent) as directory:
        pending_save = Path(directory) / SAVE_FILE.name
        pending_save.write_text(json.dumps(document, indent=2) + '\n', encoding='utf-8')
        pending_save.replace(SAVE_FILE)


class SaveUnpickler(pickle.Unpickler):
    def find_class(self, module, name):
        if (module, name) in {('ball', 'Ball'), ('boy', 'Boy'), ('ground', 'Ground'), ('zombie', 'Zombie')}:
            return super().find_class(module, name)
        raise pickle.UnpicklingError(f'Unsupported save object {module}.{name}')


def _restore_object(cls, state):
    obj = cls.__new__(cls)
    obj.__setstate__(state)
    return obj


def _load_legacy_world(state):
    from ball import Ball
    from boy import Boy
    from ground import Ground
    from zombie import Zombie

    boy = _restore_object(Boy, state['boy'])
    boy.pause()
    balls = [_restore_object(Ball, data) for data in state['balls']]
    zombies = [_restore_object(Zombie, data) for data in state['zombies']]
    set_up(Ground(), boy, balls, zombies)


def load():
    with SAVE_FILE.open(encoding='utf-8') as data_file:
        document = json.load(data_file)

    try:
        version = document['version']
        if version not in (1, 2):
            raise ValueError(f'Unsupported save version {version}')
        payload = base64.b64decode(document['pickle_base64'], validate=True)
        state = SaveUnpickler(BytesIO(payload)).load()
        if version == 1:
            _load_legacy_world(state)
            return

        layers, pairs, boy = state['world'], state['collision_pairs'], state['boy']
        if (not isinstance(layers, list) or len(layers) != len(world)
                or any(not isinstance(layer, list) for layer in layers)
                or not isinstance(pairs, dict) or boy not in layers[1]):
            raise ValueError('Invalid world data')
        # 저장 당시의 키 입력을 로드 후에 이어받지 않는다.
        boy.pause()
    except (pickle.UnpicklingError, EOFError, AttributeError, KeyError, TypeError) as error:
        raise ValueError(f'Invalid save data: {error}') from error

    world[:] = layers
    collision_pairs.clear()
    collision_pairs.update(pairs)
    common.boy = boy


# ---------------- 충돌 처리 ----------------

def collide(a, b):
    left_a, bottom_a, right_a, top_a = a.get_bb()
    left_b, bottom_b, right_b, top_b = b.get_bb()

    if left_a > right_b: return False
    if right_a < left_b: return False
    if top_a < bottom_b: return False
    if bottom_a > top_b: return False

    return True


def add_collision_pair(group, a, b):
    if group not in collision_pairs:
        print(f'Added new group {group}')
        collision_pairs[group] = [[], []]
    if a:
        collision_pairs[group][0].append(a)
    if b:
        collision_pairs[group][1].append(b)


def remove_collision_pair(group, a, b):
    if group in collision_pairs:
        if a and a in collision_pairs[group][0]:
            collision_pairs[group][0].remove(a)
        if b and b in collision_pairs[group][1]:
            collision_pairs[group][1].remove(b)


def handle_collisions():
    for group, pairs in collision_pairs.items():
        for a in pairs[0][:]:          # 충돌 처리 중 객체가 삭제될 수 있으므로 복사본으로 순회
            for b in pairs[1][:]:
                if a not in pairs[0]:  # a 가 이미 삭제되었으면 중단
                    break
                if b not in pairs[1]:
                    continue
                if collide(a, b):
                    a.handle_collision(group, b)
                    b.handle_collision(group, a)


