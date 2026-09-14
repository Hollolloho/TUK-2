#include "general.h"
#include <random>
using namespace std;

random_device rd;
mt19937 gen(rd());
uniform_real_distribution<float> dls(0.0f, 1.0f);

double lastTime{};
double elapsedTime = 0.0;
bool press_t = false;

void Timerfun()
{
	double currentTime = glfwGetTime();
	double deltaTime = static_cast<double>(currentTime - lastTime);

	lastTime = currentTime;
	elapsedTime += deltaTime;

	if (elapsedTime >= 1.0)
	{
		elapsedTime -= 1.0;

		float r = dls(gen);
		float g = dls(gen);
		float b = dls(gen);

		glClearColor(r, g, b, 1.0f);
	}
}

void InputKey(GLFWwindow* window, int key, int scancode, int action, int mods)
{
	if (action != GLFW_PRESS) return;
	
	if (key == GLFW_KEY_C)
	{
		glClearColor(0.0f, 1.0f, 1.0f, 1.0f);
		return;
	}
	else if (key == GLFW_KEY_M)
	{
		glClearColor(1.0f, 0.0f, 1.0f, 1.0f);
		return;
	}
	else if (key == GLFW_KEY_Y)
	{
		glClearColor(1.0f, 1.0f, 0.0f, 1.0f);
		return;
	}
	else if (key == GLFW_KEY_A)
	{
		float r = dls(gen);
		float g = dls(gen);
		float b = dls(gen);

		glClearColor(r, g, b, 1.0f);
		return;
	}
	else if (key == GLFW_KEY_G)
	{
		glClearColor(0.5f, 0.5f, 0.5f, 1.0f);
		return;
	}
	else if (key == GLFW_KEY_K)
	{
		glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
		return;
	}
	else if (key == GLFW_KEY_T)
	{
		press_t = true;
	}
	else if (key == GLFW_KEY_S)
	{
		press_t = false;
	}
}


int main()
{
	if (!glfwInit())
	{
		cerr << "GLFW 초기화 실패" << endl;
		return -1;
	}
	
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

	GLFWwindow* window = glfwCreateWindow(800, 600, "OpenGL", nullptr, nullptr);

	if (!window)
	{
		cerr << "윈도우 생성 실패" << endl;
		glfwTerminate();
		return -1;
	}

	glfwMakeContextCurrent(window);
	glfwSetKeyCallback(window, InputKey);

	glewExperimental = GL_TRUE;
	
	if (glewInit() != GLEW_OK)
	{
		cerr << "GLEW 초기화 실패" << endl;
		return -1;
	}

	glViewport(0, 0, 800, 600);	//윈도우에 보이는 영역
	glClearColor(1.0f, 1.0f, 1.0f, 1.0f); //RGB 흰색

	while (!glfwWindowShouldClose(window))
	{
		if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
		{
			glfwSetWindowShouldClose(window, true);
		}

		glClear(GL_COLOR_BUFFER_BIT);

		if (press_t)
		{
			Timerfun();
		}

		glfwSwapBuffers(window);
		glfwPollEvents();
	}

	glfwDestroyWindow(window);
	glfwTerminate();
	return 0;
}