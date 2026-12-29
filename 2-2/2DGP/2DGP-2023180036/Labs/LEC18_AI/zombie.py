import random
import math

from pico2d import load_image, load_font, draw_rectangle, get_canvas_width, get_canvas_height
import py_trees

import game_framework
import common

# 좀비 달리기 속력: km/h -> 픽셀/초
PIXEL_PER_METER = (10.0 / 0.3)  # 10 pixel 30 cm
RUN_SPEED_KMPH = 10.0  # Km / Hour
RUN_SPEED_MPM = (RUN_SPEED_KMPH * 1000.0 / 60.0)
RUN_SPEED_MPS = (RUN_SPEED_MPM / 60.0)
RUN_SPEED_PPS = (RUN_SPEED_MPS * PIXEL_PER_METER)

# 좀비 애니메이션 속도: 0.5초에 10프레임
TIME_PER_ACTION = 0.5
ACTION_PER_TIME = 1.0 / TIME_PER_ACTION
FRAMES_PER_ACTION = 10

ANIMATION_NAMES = ['Walk', 'Idle']
ARRIVAL_DISTANCE = 10.0
DETECTION_DISTANCE = 7.0 * PIXEL_PER_METER


class SetTargetLocation(py_trees.behaviour.Behaviour):
    def __init__(self, namespace):
        super().__init__(name='Set Target Location')
        self.blackboard = self.attach_blackboard_client(namespace=namespace)
        self.blackboard.register_key(key='target', access=py_trees.common.Access.WRITE)
        self.blackboard.target = None

    def update(self):
        x = random.randint(100, get_canvas_width() - 100)
        y = random.randint(100, get_canvas_height() - 100)
        self.blackboard.target = (x, y)
        return py_trees.common.Status.SUCCESS


class MoveTo(py_trees.behaviour.Behaviour):
    def __init__(self, zombie, namespace):
        super().__init__(name='Move To')
        self.zombie = zombie
        self.blackboard = self.attach_blackboard_client(namespace=namespace)
        self.blackboard.register_key(key='target', access=py_trees.common.Access.READ)

    def update(self):
        zombie = self.zombie
        tx, ty = self.blackboard.target
        dx, dy = tx - zombie.x, ty - zombie.y
        distance = math.hypot(dx, dy)

        if distance > ARRIVAL_DISTANCE:
            zombie.dir = math.atan2(dy, dx)
            step = min(distance, RUN_SPEED_PPS * game_framework.frame_time)
            zombie.x += dx / distance * step
            zombie.y += dy / distance * step
            if distance - step > ARRIVAL_DISTANCE:
                zombie.speed = RUN_SPEED_PPS
                zombie.state = 'Walk'
                return py_trees.common.Status.RUNNING

        zombie.speed = 0.0
        zombie.state = 'Idle'
        return py_trees.common.Status.SUCCESS

class IsBoyNearby(py_trees.behaviour.Behaviour):
    def __init__(self, zombie, namespace):
        super().__init__(name='Is Boy Nearby')
        self.zombie = zombie

    def update(self):
        boy = common.boy
        if boy is not None and math.hypot(boy.x - self.zombie.x, boy.y - self.zombie.y) <= DETECTION_DISTANCE:
            return py_trees.common.Status.SUCCESS
        return py_trees.common.Status.FAILURE


class MoveToBoy(MoveTo):
    def __init__(self, zombie, namespace):
        super().__init__(zombie, namespace)
        self.name = 'Move To Boy'
        self.blackboard.register_key(key='target', access=py_trees.common.Access.WRITE)

    def update(self):
        self.blackboard.target = (common.boy.x, common.boy.y)
        return super().update()


class IsBoyStronger(py_trees.behaviour.Behaviour):
    def __init__(self, zombie):
        super().__init__(name='Is Boy Stronger')
        self.zombie = zombie

    def update(self):
        if common.boy.ball_count > self.zombie.ball_count:
            return py_trees.common.Status.SUCCESS
        return py_trees.common.Status.FAILURE


class FleeBoy(MoveTo):
    def __init__(self, zombie, namespace):
        super().__init__(zombie, namespace)
        self.name = 'Flee Boy'
        self.blackboard.register_key(key='target', access=py_trees.common.Access.WRITE)

    def update(self):
        width, height = get_canvas_width(), get_canvas_height()
        boy = common.boy
        dx, dy = self.zombie.x - boy.x, self.zombie.y - boy.y
        distance = math.hypot(dx, dy)
        if distance == 0:
            dx, dy, distance = 1.0, 0.0, 1.0
        self.blackboard.target = (
            max(0, min(width - 1, self.zombie.x + dx / distance * DETECTION_DISTANCE)),
            max(0, min(height - 1, self.zombie.y + dy / distance * DETECTION_DISTANCE)),
        )
        super().update()
        return py_trees.common.Status.RUNNING


class SetPatrolLocation(py_trees.behaviour.Behaviour):
    def __init__(self, zombie, namespace):
        super().__init__(name='Set Patrol Location')
        self.zombie = zombie
        self.blackboard = self.attach_blackboard_client(namespace=namespace)
        self.blackboard.register_key(key='target', access=py_trees.common.Access.WRITE)
        self.blackboard.target = None

    def update(self):
        self.blackboard.target = self.zombie.patrol_locations[self.zombie.patrol_index]
        return py_trees.common.Status.SUCCESS


class MoveToPatrol(MoveTo):
    def update(self):
        status = super().update()
        if status == py_trees.common.Status.SUCCESS:
            self.zombie.patrol_index = (self.zombie.patrol_index + 1) % len(self.zombie.patrol_locations)
        return status


class Zombie:
    images = None
    font = None
    marker_image = None

    def load_images(self):
        if Zombie.images is None:
            Zombie.images = {
                name: [load_image(f'./zombie/{name} ({i}).png') for i in range(1, 11)]
                for name in ANIMATION_NAMES
            }
            Zombie.font = load_font('ENCR10B.TTF', 40)
            Zombie.marker_image = load_image('hand_arrow.png')

    def __init__(self, x=None, y=None):
        self.load_images()
        self.x = x if x is not None else random.randint(100, get_canvas_width() - 100)
        self.y = y if y is not None else random.randint(100, get_canvas_height() - 100)
        self.dir = 0.0  # 이동 방향 (라디안)
        self.speed = 0.0
        self.frame = random.randint(0, 9)
        self.state = 'Idle'
        self.ball_count = 0  # 주운 공의 개수
        self.patrol_locations = [
            (43, 274), (1118, 274), (1050, 494), (575, 804),
            (235, 991), (575, 804), (1050, 494), (1118, 274),
        ]
        self.patrol_index = 0

        self.behavior_tree = self.build_behavior_tree()

    def build_behavior_tree(self):
        root = py_trees.composites.Selector(name='flee chase or patrol', memory=False)
        namespace = f'/zombies/{root.id}'
        self.blackboard = root.attach_blackboard_client(name='Zombie', namespace=namespace)
        self.blackboard.register_key(key='target', access=py_trees.common.Access.READ)
        flee = py_trees.composites.Sequence(name='flee', memory=False)
        flee.add_children([IsBoyNearby(self, namespace), IsBoyStronger(self), FleeBoy(self, namespace)])
        chase = py_trees.composites.Sequence(name='chase', memory=False)
        chase.add_children([IsBoyNearby(self, namespace), MoveToBoy(self, namespace)])
        patrol = py_trees.composites.Sequence(name='patrol', memory=True)
        patrol.add_children([SetPatrolLocation(self, namespace), MoveToPatrol(self, namespace)])
        root.add_children([flee, chase, patrol])
        return py_trees.trees.BehaviourTree(root)

    def update(self):
        dt = game_framework.frame_time
        self.frame = (self.frame + FRAMES_PER_ACTION * ACTION_PER_TIME * dt) % FRAMES_PER_ACTION
        self.behavior_tree.tick()

    def draw(self):
        image = Zombie.images[self.state][int(self.frame)]
        if math.cos(self.dir) < 0:  # 왼쪽을 향하고 있으면 좌우 반전
            image.composite_draw(0, 'h', self.x, self.y, 100, 100)
        else:
            image.draw(self.x, self.y, 100, 100)
        Zombie.font.draw(self.x - 10, self.y + 60, f'{self.ball_count}', (0, 0, 255))
        target = self.blackboard.target
        if target is not None:
            tx, ty = target
            Zombie.marker_image.draw(tx + 25, ty - 25)
        draw_rectangle(*self.get_bb())

    # 바운딩 박스: (left, bottom, right, top)
    def get_bb(self):
        return self.x - 50, self.y - 50, self.x + 50, self.y + 50

    def handle_collision(self, group, other):
        if group == 'zombie:ball':
            self.ball_count += 1


class BlackboardDisplay:
    def __init__(self, blackboard):
        self.blackboard = blackboard
        self.image = load_image('blackboard.png')
        self.font = load_font('ENCR10B.TTF', 18)

    def update(self):
        pass

    def draw(self):
        width, height = 252, 119
        margin = 16
        left = get_canvas_width() - width - margin
        center_y = get_canvas_height() - height // 2 - margin
        self.image.draw(left + width // 2, center_y, width, height)
        self.font.draw(left + 16, center_y + 19, 'Blackboard', (255, 235, 180))
        target = self.blackboard.target
        value = f'({target[0]:.0f}, {target[1]:.0f})' if target is not None else '--'
        self.font.draw(left + 16, center_y - 15, f'target: {value}', (255, 255, 255))
