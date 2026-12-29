// 실습 코드의 입력 처리와 이동 계산을 그대로 검사한다.
#ifdef NDEBUG
#undef NDEBUG
#endif
#define main Practice24Main
#include "../Pratice24.cpp"
#undef main
#include <cassert>

void Press(int key, int mods = 0)
{
	keyCallback(nullptr, key, 0, GLFW_PRESS, mods);
}

bool Near(float a, float b)
{
	return abs(a - b) < 0.0001f;
}

int main()
{
	ResetScene();
	assert(!firstPerson && viewBox == 4 && !truck.moving);
	Press(GLFW_KEY_N);
	assert(viewBox == 4);
	Press(GLFW_KEY_V);
	Press(GLFW_KEY_N);
	assert(firstPerson && viewBox == 0);
	Press(GLFW_KEY_N, GLFW_MOD_SHIFT);
	assert(viewBox == 4);

	// 적재 예약만으로는 위치가 바뀌지 않고, 멈춘 벨트에서는 기다린다.
	glm::mat4 original = boxes[0].GetTransform(glm::mat4(1.f));
	Press(GLFW_KEY_1);
	StartAnime(0.5f);
	assert(boxes[0].loadRequested && !boxes[0].loading && !boxes[0].loaded);
	assert(boxes[0].GetTransform(glm::mat4(1.f)) == original);
	Press(GLFW_KEY_B);
	StartAnime(0.5f);
	assert(Near(boxes[0].distance, 0.5f));
	for (int i = 0; i < 5; ++i)
	{
		Press(GLFW_KEY_1 + i);
		assert(boxes[i].loadRequested && !boxes[i].loaded && !boxes[i].loading);
	}

	// 끝에 도착한 순간에도 위치와 회전이 이어진다.
	boxes[4].Update((pathLength - boxes[4].distance) / beltSpeed);
	assert(boxes[4].loading && !boxes[4].loaded && Near(boxes[4].loadTime, 0.f));
	glm::mat4 atEnd = BeltTransform(glm::mat4(1.f), pathLength, 0.9f);
	assert(boxes[4].GetTransform(glm::mat4(1.f)) == atEnd);
	glm::mat4 before = boxes[4].GetTransform(glm::mat4(1.f));
	Press(GLFW_KEY_5);
	assert(boxes[4].GetTransform(glm::mat4(1.f)) == before);
	assert(!boxes[4].loadRequested);
	// 벨트를 멈춰도 이미 시작한 공중 이동은 계속된다.
	Press(GLFW_KEY_B);
	StartAnime(loadDuration * 0.125f);
	glm::vec3 pos = glm::vec3(boxes[4].GetTransform(glm::mat4(1.f))[3]);
	assert(Near(pos.x, 3.f) && Near(pos.z, -2.f) && pos.y > 0.9f && pos.y < 4.f);
	StartAnime(loadDuration * 0.125f);
	assert(Near(boxes[4].GetTransform(glm::mat4(1.f))[3].y, 4.f));
	StartAnime(loadDuration * 0.25f);
	pos = glm::vec3(boxes[4].GetTransform(glm::mat4(1.f))[3]);
	assert(Near(pos.x, (3.f + truck.position.x + 1.35f) / 2.f) && Near(pos.y, 4.f));
	StartAnime(loadDuration * 0.25f);
	Press(GLFW_KEY_G);
	StartAnime(loadDuration * 0.125f);
	pos = glm::vec3(boxes[4].GetTransform(glm::mat4(1.f))[3]);
	assert(Near(pos.x, truck.position.x + 1.35f) && Near(pos.z, truck.position.z + 0.4f));
	assert(pos.y > 1.07f && pos.y < 4.f && !boxes[4].loaded);
	Press(GLFW_KEY_G);
	StartAnime(loadDuration * 0.125f - 0.0001f);
	before = boxes[4].GetTransform(glm::mat4(1.f));
	StartAnime(0.0002f);
	assert(boxes[4].loaded && !boxes[4].loading);
	assert(glm::length(glm::vec3(boxes[4].GetTransform(glm::mat4(1.f))[3] - before[3])) < 0.001f);
	Press(GLFW_KEY_B);
	StartAnime(pathLength + loadDuration);
	for (const Box& box : boxes)
	{
		assert(box.loaded && !box.loading && !box.loadRequested && Near(box.distance, pathLength));
	}

	before = boxes[4].GetTransform(glm::mat4(1.f));
	Press(GLFW_KEY_G);
	keyCallback(nullptr, GLFW_KEY_G, 0, GLFW_REPEAT, 0);
	assert(truck.moving);
	StartAnime(0.1f);
	glm::mat4 after = boxes[4].GetTransform(glm::mat4(1.f));
	assert(Near(after[3].x - before[3].x, -0.2f) && Near(after[3].z, before[3].z));
	assert(Near(boxes[0].distance, pathLength));
	Press(GLFW_KEY_G);
	float stoppedX = truck.position.x;
	StartAnime(1.f);
	assert(Near(truck.position.x, stoppedX));
	Press(GLFW_KEY_G);
	StartAnime(100.f);
	assert(!truck.moving && Near(truck.position.x, -4.f) && truck.direction == 1.f);
	StartAnime(1.f);
	assert(Near(truck.position.x, -4.f));
	Press(GLFW_KEY_G);
	StartAnime(0.5f);
	assert(Near(truck.position.x, -3.f));
	StartAnime(100.f);
	assert(!truck.moving && Near(truck.position.x, 4.f) && truck.direction == -1.f);
	Press(GLFW_KEY_G);
	StartAnime(0.5f);
	assert(Near(truck.position.x, 3.f));

	// 카메라가 선택한 상자의 앞쪽 점을 화면 중앙에 놓는지 확인한다.
	for (int loaded = 0; loaded < 2; ++loaded)
	{
		boxes[4].loaded = loaded != 0;
		for (float distance : { 0.f, straightLength + cornerLength / 2.f, pathLength - 0.1f })
		{
			boxes[4].distance = distance;
			glm::mat4 model = boxes[4].GetTransform(glm::mat4(1.f));
			float height = loaded ? 0.7f : 0.35f;
			glm::vec4 center = SceneTransform() * model * glm::vec4(0.f, height, -2.f, 1.f);
			assert(center.w > 0.f && Near(center.x / center.w, 0.f) && Near(center.y / center.w, 0.f));
		}
	}

	Press(GLFW_KEY_V);
	Press(GLFW_KEY_P, GLFW_MOD_SHIFT);
	assert(!perspective);
	Press(GLFW_KEY_R);
	assert(!firstPerson && viewBox == 4 && perspective && !conveyor.moving);
	assert(!truck.moving && truck.direction == -1.f && Near(truck.position.x, 1.2f));
	for (int i = 0; i < 5; ++i)
	{
		assert(!boxes[i].loaded && !boxes[i].loading && !boxes[i].loadRequested);
		assert(Near(boxes[i].loadTime, 0.f) && Near(boxes[i].distance, i * pathLength / 5.f));
	}
	// 선택하지 않은 상자는 기존처럼 끝에서 처음으로 순환한다.
	Press(GLFW_KEY_B);
	StartAnime(pathLength + 0.25f);
	assert(Near(boxes[0].distance, 0.25f) && !boxes[0].loading);
	Press(GLFW_KEY_5);
	StartAnime(pathLength - boxes[4].distance + loadDuration / 2.f);
	assert(boxes[4].loading && Near(boxes[4].loadTime, loadDuration / 2.f));
	Press(GLFW_KEY_R);
	assert(!boxes[4].loading && !boxes[4].loadRequested && Near(boxes[4].loadTime, 0.f));
	cout << "Practice 24 movement, loading, camera and reset checks passed\n";
}
