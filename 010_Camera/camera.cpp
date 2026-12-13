#include<glad/glad.h>
#include<GLFW/glfw3.h>
#define STB_IMAGE_IMPLEMENTATION
#include<stb_image.h>
#include<glm/glm.hpp>
#include<glm/gtc/matrix_transform.hpp>
#include<glm/gtc/type_ptr.hpp>
#include<vector>
#include<string>
#include<cmath>
#include<iostream>
#include"Shader.h"
void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void processKey(GLFWwindow* window);

//自定义监听鼠标移动事件的函数
void mouse_callback(GLFWwindow* window, double xPos, double yPos);

//监听鼠标滚轮
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);

//自由移动：首先设置一个摄像机系统（所有坐标都是世界坐标系下的）摄像机：camera
glm::vec3 cameraPos = glm::vec3(0.0f, 0.0f, 3.0f);//相机的初始位置
glm::vec3 cameraFront = glm::vec3(0.0f, 0.0f, -1.0f);//相机的初始观察方向（就是看向哪个方向）
glm::vec3 cameraUp = glm::vec3(0.0f, 1.0f, 0.0f);//up，向上向量
//delta Δ 变化量，差值
float deltaTime = 0.0f;//当前帧与上一帧的时间差
float lastFrame = 0.0f;//上一帧时间

//定义鼠标初始位置，这里定义为屏幕中心(开始窗口尺寸是800*600）
float yaw = -90.0f;//偏航角  yaw=0表示x轴的正方向，现在是-90.0f表示逆时针旋转90度指向z的负半轴
float pitch = 0.0f;//俯仰角  pitch=0表示水平向前，不抬头也不低头

float lastX = 800.0f / 2.0;
float lastY = 600.0f / 2.0;
bool firstMouse = true;//检验我们是否是第一次获取鼠标的输入
float fov = 45.0f;//视野角度
float projectionH = 600;
float projectionW = 800;
bool cursorLocked = true;//标记：是否在用鼠标控制视角,实现按住alt显示光标
int main()
{
	if (!glfwInit())
	{
		std::cout << "Failed to initialize glfw" << std::endl;
		glfwTerminate();
		return -1;
	}
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

	GLFWwindow* window = glfwCreateWindow(800, 600, "CoordinateSystems", NULL, NULL);

	if (window == nullptr)
	{
		std::cout << "Failed to Create window" << std::endl;
		glfwTerminate();
		return -1;
	}
	glfwMakeContextCurrent(window);
	glfwSwapInterval(1); // 开垂直同步，让帧率跟随显示器刷新率
	glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

	if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
	{
		std::cout << "Failed to load glad" << std::endl;
		glfwTerminate();
		return -1;
	}
	glViewport(0, 0, 800, 600);
	//检查是否成功
	int success;
	char infoLog[512];
	//顶点着色器
	const char* vertexShaderSource = R"(
			#version 330 core
			uniform mat4 modelMat;
			uniform mat4 viewMat;
			uniform mat4 projectionMat;
			layout ( location = 0 ) in vec3 aPos;
			layout ( location = 1 ) in vec2 aCoord;
			out vec2 texCoord;
			void main()
			{
				gl_Position = projectionMat * viewMat * modelMat * vec4(aPos,1.0f);
				texCoord = aCoord;
			}
)";
	unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
	glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);//**传 NULL 的含义：告诉 OpenGL，每一段源码都是 C 风格以 `\0` 空字符结尾的字符串，让 OpenGL 自己遍历到结束**，这就是 LearnOpenGL 示例里最常用写法。
	glCompileShader(vertexShader);
	glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);
	if (!success)
	{
		glGetShaderInfoLog(vertexShader, 512, NULL, infoLog);
		std::cout << "ERROR::SHADER::VERTEX::\t" << infoLog << std::endl;
		glfwTerminate();
		return -1;
	}
	//片元着色器
	const char* fragmentShaderSource = R"(
		#version 330 core
		uniform sampler2D texture1;
		uniform sampler2D texture2;
		in vec2 texCoord;
		out vec4 FragColor;
		void main()
		{
			FragColor = mix(texture(texture1,texCoord),texture(texture2,texCoord),0.5f);
		}
		)";
	unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
	glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
	glCompileShader(fragmentShader);
	glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
	if (!success)
	{
		glGetShaderInfoLog(fragmentShader, 512, NULL, infoLog);
		std::cout << "ERROR::SHADER::FRAGMENT::\t" << infoLog << std::endl;
		glfwTerminate();
		return -1;
	}
	//渲染程序
	unsigned int program0 = glCreateProgram();
	glAttachShader(program0, vertexShader);
	glAttachShader(program0, fragmentShader);
	glLinkProgram(program0);
	glGetProgramiv(program0, GL_LINK_STATUS, &success);
	if (!success)
	{
		glGetProgramInfoLog(program0, 512, NULL, infoLog);
		std::cout << "ERROR::PROGRAM::LINK::\t" << infoLog << std::endl;
		glfwTerminate();
		return -1;
	}
	//纹理1
	unsigned int texture1;
	glGenTextures(1, &texture1);
	glBindTexture(GL_TEXTURE_2D, texture1);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	stbi_set_flip_vertically_on_load(true);
	int width, height, nrChannel;
	unsigned char* data1 = stbi_load("E:/OpenGl_learn/OpenGl_learn_begin/textures/container.jpg", &width, &height, &nrChannel, 0);
	if (data1)
	{
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data1);
		glGenerateMipmap(GL_TEXTURE_2D);
	}
	else
	{
		std::cout << "Failed to create texture1" << std::endl;
		glfwTerminate();
		return -1;
	}
	stbi_image_free(data1);
	//纹理2
	unsigned int texture2;
	glGenTextures(1, &texture2);
	glBindTexture(GL_TEXTURE_2D, texture2);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST_MIPMAP_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	unsigned char* data2 = stbi_load("E:/OpenGl_learn/OpenGl_learn_begin/textures/awesomeface.png", &width, &height, &nrChannel, 0);
	if (data2)
	{
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data2);
		glGenerateMipmap(GL_TEXTURE_2D);
	}
	else
	{
		std::cout << "Failed to create texture2" << std::endl;
		glfwTerminate();
		return -1;
	}
	stbi_image_free(data2);

	//VAO,VBO,EBO
	unsigned int VAO, VBO, EBO;
	glGenVertexArrays(1, &VAO);
	glBindVertexArray(VAO);
	//VAO
	float indicesV[] =
	{
		-0.5f, -0.5f, -0.5f,  0.0f, 0.0f,
		 0.5f, -0.5f, -0.5f,  1.0f, 0.0f,
		 0.5f,  0.5f, -0.5f,  1.0f, 1.0f,
		 0.5f,  0.5f, -0.5f,  1.0f, 1.0f,
		-0.5f,  0.5f, -0.5f,  0.0f, 1.0f,
		-0.5f, -0.5f, -0.5f,  0.0f, 0.0f,

		-0.5f, -0.5f,  0.5f,  0.0f, 0.0f,
		 0.5f, -0.5f,  0.5f,  1.0f, 0.0f,
		 0.5f,  0.5f,  0.5f,  1.0f, 1.0f,
		 0.5f,  0.5f,  0.5f,  1.0f, 1.0f,
		-0.5f,  0.5f,  0.5f,  0.0f, 1.0f,
		-0.5f, -0.5f,  0.5f,  0.0f, 0.0f,

		-0.5f,  0.5f,  0.5f,  1.0f, 0.0f,
		-0.5f,  0.5f, -0.5f,  1.0f, 1.0f,
		-0.5f, -0.5f, -0.5f,  0.0f, 1.0f,
		-0.5f, -0.5f, -0.5f,  0.0f, 1.0f,
		-0.5f, -0.5f,  0.5f,  0.0f, 0.0f,
		-0.5f,  0.5f,  0.5f,  1.0f, 0.0f,

		 0.5f,  0.5f,  0.5f,  1.0f, 0.0f,
		 0.5f,  0.5f, -0.5f,  1.0f, 1.0f,
		 0.5f, -0.5f, -0.5f,  0.0f, 1.0f,
		 0.5f, -0.5f, -0.5f,  0.0f, 1.0f,
		 0.5f, -0.5f,  0.5f,  0.0f, 0.0f,
		 0.5f,  0.5f,  0.5f,  1.0f, 0.0f,

		-0.5f, -0.5f, -0.5f,  0.0f, 1.0f,
		 0.5f, -0.5f, -0.5f,  1.0f, 1.0f,
		 0.5f, -0.5f,  0.5f,  1.0f, 0.0f,
		 0.5f, -0.5f,  0.5f,  1.0f, 0.0f,
		-0.5f, -0.5f,  0.5f,  0.0f, 0.0f,
		-0.5f, -0.5f, -0.5f,  0.0f, 1.0f,

		-0.5f,  0.5f, -0.5f,  0.0f, 1.0f,
		 0.5f,  0.5f, -0.5f,  1.0f, 1.0f,
		 0.5f,  0.5f,  0.5f,  1.0f, 0.0f,
		 0.5f,  0.5f,  0.5f,  1.0f, 0.0f,
		-0.5f,  0.5f,  0.5f,  0.0f, 0.0f,
		-0.5f,  0.5f, -0.5f,  0.0f, 1.0f
	};
	if (sizeof(indicesV) / sizeof(float) != 180)
	{
		std::cout << "顶点数据有问题，当前有" << sizeof(indicesV) / sizeof(float) << "个float" << std::endl;
		glfwTerminate();
		return -1;
	}
	glGenBuffers(1, &VBO);
	glBindBuffer(GL_ARRAY_BUFFER, VBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(indicesV), indicesV, GL_STATIC_DRAW);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(float) * 5, (void*)0);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(float) * 5, (void*)(sizeof(float) * 3));
	glEnableVertexAttribArray(1);

	//绑定纹理单元
	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, texture1);
	glActiveTexture(GL_TEXTURE1);
	glBindTexture(GL_TEXTURE_2D, texture2);

	//开启深度测试Z_Buffer
	glEnable(GL_DEPTH_TEST);

	//绘制十个立方体的位置
	glm::vec3 cubePositions[] = {
	  glm::vec3(0.0f,  0.0f,  0.0f),
	  glm::vec3(2.0f,  5.0f, -15.0f),
	  glm::vec3(-1.5f, -2.2f, -2.5f),
	  glm::vec3(-3.8f, -2.0f, -12.3f),
	  glm::vec3(2.4f, -0.4f, -3.5f),
	  glm::vec3(-1.7f,  3.0f, -7.5f),
	  glm::vec3(1.3f, -2.0f, -2.5f),
	  glm::vec3(1.5f,  2.0f, -2.5f),
	  glm::vec3(1.5f,  0.2f, -1.5f),
	  glm::vec3(-1.3f,  1.0f, -1.5f)
	};




	//摄像机的位置:就是世界空间中一个指向摄像机位置的向量
	glm::vec3 cameraPos1 = glm::vec3(0.0f, 0.0f, 3.0f);

	//摄像机的方向:摄像机指向哪个方向（摄像机指向摄像机空间的z轴负方向）摄像机的朝向是对着场景原点的
	
	glm::vec3 cameraTarget = glm::vec3(0.0f, 0.0f, 0.0f);//场景原点
	
	/*glm::normalize()
	* normal  标准的，正规的
	* normalize  使标准化，归一化
	* 函数作用就是把向量归一化为单位向量
	*/
	//（右手系）
	glm::vec3 cameraDirection = glm::normalize(cameraPos1 - cameraTarget);//方向向量，是摄像机空间内z正半轴的方向
	//右轴（右向量）表示摄像机空间的x轴正方向
	/*找右轴的一个方法：
	* 先定义一个上向量（认为是世界坐标的y轴），然后吧这个上向量和第二步得到的方向向量叉乘
	* 然后得到一个垂直于方向向量的向量，当作x轴正方向向量
	*/
	/*glm::cross(up, cameraDirection)
	* cross  叉乘
	* 求两个三维向量的叉乘，只能叉乘vec3类型的两个向量
	*/
	glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f);
	glm::vec3 cameraRight = glm::normalize(glm::cross(up, cameraDirection));

	//上轴，用得到的右轴和方向向量叉乘
	glm::vec3 cameraUp1 = glm::cross(cameraDirection, cameraRight);


	//Look At矩阵：（就是观察矩阵）
	/*矩阵的一个好处就是如果你使用三个相互垂直的轴定义了一个坐标空间，你可以用这三个轴外加一个
	平移向量来创建一个矩阵，并且你可以用这个矩阵乘以任何向量来讲其变换到那个坐标空间*/
	/*lookat矩阵的形式：
	* LookAt = | Rx  Ry  Rz  0 |       | 1  0  0  -Px |
	*		   | Ux  Uy  Uz  0 |   *   | 0  1  0  -Py |
	*		   | Dx  Dy  Dz  0 |       | 0  0  1  -Pz |
	*		   | 0   0   0   1 |       | 0  0  0  1   |
	* 
	* R是右向量，U是上向量，D是方向向量，P是相机位置向量
	* 这个LookAt矩阵就能很高效的把所有世界坐标变化到刚刚定义的观察空间
	*/
	/*glm::lookAt函数
	* 参数一：摄像机位置，vec3类型，摄像机再世界坐标系下的坐标
	* 参数二：目标点，摄像机看向哪里，vec3类型，世界坐标的点（通过参数一和二可以计算出方向向量）
	* 参数三：世界上方向向量，就是用来算右轴的那个up，叉乘用，一般固定写（0，1，0）世界坐标y轴
	* 
	* 函数作用就是自动完成上面叉乘，然后建立出lookAt矩阵
	*/
	glm::mat4 view;
	view = glm::lookAt(glm::vec3(0.0f, 0.0f, 3.0f), 
		glm::vec3(0.0f, 0.0f, 0.0f),
		glm::vec3(0.0f, 1.0f, 0.0f));




	//**欧拉角**//
	/*
	* 一共有三种欧拉角
	* 俯仰角：Pitch 描述我们如何往上或往下看的角
	* 偏航角：Yaw  往左和往右看的程度
	* 滚转角：Roll  表示我们如何反转摄像机
	* 
	* 我们这里只看俯仰角和偏航角，滚转角一般不会通过鼠标操作
	*/
	//鼠标输入
	/*glfwSetInputMode(window,GLFW_CURSOR,GLFW_CURSOR_DISABLED);
	* mode:模式   glfwSetInputMode:设置GLFW的输入模式
	* 参数1：GLFW窗口对象类型，代表你创建出来的窗口
	* 参数2：要修改的哪一类输入模式，这里CURSOR cursor：光标，鼠标指针
	* 就是我们要修改的是鼠标光标相关的输入模式
	* 参数3：给这个模式设置成什么值
	* disabled 禁用 就是光标禁用模式
	* 光标模式一共三个常用选项：GLFW_CURSOR_NORMAL 正常模式，光标可见，鼠标移动到窗口边缘就停住
	* GLFW_CURSOR_HIDDEN：光标看不见，但是光标仍然收屏幕边界相知，挪到窗口外就停，不适合FPS转头
	* GLFW_CURSOR_DISABLED 光标隐藏，并且GLFW进入原始鼠标移动捕获：鼠标可以无限拖动，不会卡在
	* 窗口边框，持续向cursorPosCallback输出鼠标偏移量
	* 
	* 函数作用：窗口内鼠标箭头像是，鼠标移动不会被屏幕和窗口挡住，鼠标持续的唯一会送到你注册的
	* glfwSetCursorPosCallback回调，用来计算yaw，pitch
	*/
	//隐藏鼠标并捕捉（Capture）
	glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
	//Cursor：光标 Pos：position，位置
	/*
	* 给指定窗口绑定一个函数，当鼠标光标在这个窗口内位置发生改变时，
	* GLFW 会自动调用你提供的回调函数，把新的光标坐标传进去，自动赋值给xpos，ypos
	*/
	glfwSetCursorPosCallback(window, mouse_callback);


	//缩放 Zoom
	/*当视野范围变小时，由于屏幕大小不变，所以投影出来的物体就会被拉伸，产生放大了的感觉，我们会使用鼠标滚轮来放大
	*/
	/*glfwSetScrollCallback(window, scrool_callback);
	* scroll 滚动
	* 当鼠标滚动时自动调用scroll_callback
	*/
	glfwSetScrollCallback(window, scroll_callback);

	
	while (!glfwWindowShouldClose(window))
	{
		float currentFrame = glfwGetTime();
		deltaTime = currentFrame - lastFrame;
		lastFrame = currentFrame;
		glfwPollEvents();
		processKey(window);
		glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);//开启Z_Buffer后要清理Z_Buffer

		bool altHold = glfwGetKey(window, GLFW_KEY_LEFT_ALT) == GLFW_PRESS ||
			glfwGetKey(window, GLFW_KEY_RIGHT_ALT) == GLFW_PRESS;
		if (altHold)
		{
			if (cursorLocked)
			{
				glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
				cursorLocked = false;
			}
		}
		else
		{
			if (!cursorLocked)
			{
				glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
				cursorLocked = true;
			}
		}

		glUseProgram(program0);
		glBindVertexArray(VAO);
		glUniform1i(glGetUniformLocation(program0, "texture1"), 0);
		glUniform1i(glGetUniformLocation(program0, "texture2"), 1);
		//modelMat//角度正负：正角度 = 逆时针，负角度 = 顺时针

		//使用lookAt矩阵,实现摄像机围绕中心旋转,在y等于0的平面内旋转
		/*
		* LookAt 奇点（你现在遇到的）
			成因：`worldUp` 和视线方向 `front` 线性相关（平行 / 反平行），
			`cross(worldUp, front)` 得到零向量，无法构建合法正交基；
			right 轴发生不连续的跳变、画面翻转闪烁。变换不连续（当我手动吧lookAt第一个参数的camX和0.0交换时发生的
		*/
		float radius = 10.0f;//旋转圆半径
		float camX = sin(glfwGetTime()) * radius;//摄像机x坐标
		float camZ = cos(glfwGetTime()) * radius;//摄像机z坐标
		//glm::mat4 view;//这里没有报重定义错误是因为作用域的变量遮蔽
		//view = glm::lookAt(glm::vec3(camX, 0.0, camZ),
		//	glm::vec3(0.0, 0.0, 0.0), 
		//	glm::vec3(0.0, 1.0, 0.0));
		glm::mat4 view;
		//这里第二个参数的含义依然是摄像机看向的点，原本摄像机的方向向量是
		//camerFront=参数2-参数1  =》参数2=cameraFront+cameraPos
		view = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);
		glUniformMatrix4fv(glGetUniformLocation(program0, "viewMat"), 1, GL_FALSE, glm::value_ptr(view));
		
		glm::mat4 projectionMat(1.0f);

		projectionMat = glm::perspective(glm::radians(fov), projectionW / projectionH, 0.1f, 100.0f);
		glUniformMatrix4fv(glGetUniformLocation(program0, "projectionMat"), 1, GL_FALSE, glm::value_ptr(projectionMat));

		for (int i = 0; i < 10; i++)
		{
			glm::mat4 modelMat(1.0f);
			modelMat = glm::translate(modelMat, cubePositions[i]);
			float angle = 20.0f * i;
			modelMat = glm::rotate(modelMat, (float)glfwGetTime() + angle, glm::vec3(1.0f, 0.3f, 0.5f));
			glUniformMatrix4fv(glGetUniformLocation(program0, "modelMat"), 1, GL_FALSE, glm::value_ptr(modelMat));

			glDrawArrays(GL_TRIANGLES, 0, 36);
		}


		glfwSwapBuffers(window);
	}
	glfwTerminate();
	return 0;
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
	glViewport(0, 0, width, height);
	projectionH = height;
	projectionW = width;
}
void processKey(GLFWwindow* window)
{
	if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
	{
		glfwSetWindowShouldClose(window, true);
	}

	float cameraSpeed = 5.5f*deltaTime;//移动步长，移动速度，WASD每一轮事件处理里摄像机位置移动多少
	//这样可以保证不管帧数，每帧速度都一样 v=s/t 这里s=5.5f*t  =>> v=5.5f
	if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
	{
		cameraPos += cameraSpeed * cameraFront;//向摄像机看向方向移动
	}
	if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
	{
		cameraPos -= cameraSpeed * cameraFront;//向摄像机看向方向的后方移动
	}
	if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
	{
		cameraPos -= glm::normalize(glm::cross(cameraFront, cameraUp)) * cameraSpeed;
	}
	if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
	{
		cameraPos += glm::normalize(glm::cross(cameraFront, cameraUp)) * cameraSpeed;
	}
}
/*
* 在处理FPS风格摄像机的鼠标输入的时候我们必须在最终获取方向向量之前做下面几步
* 1，计算鼠标距上一帧的偏移量
* 2，把偏移量添加到摄像机的俯仰角和偏航角中
* 3，对偏航角和俯仰角进行最大和最小值的限制
* 4，计算方向向量
*/
void mouse_callback(GLFWwindow* window, double xpos, double ypos)
{
	if (!cursorLocked)
	{
		firstMouse = true;
		return;
	}
	/*鼠标刚移进窗口的那一刻，鼠标回调函数就会被调用，这时候的xpos和ypos会等于鼠标刚进入屏幕的哪一个位置，
	* 这通常是一个距离屏幕中心很远的地方，因而会产生一个很大的偏移量，所以就会导致摄像机突然跳一下
	*/
	if (firstMouse)
	{
		lastX = xpos;
		lastY = ypos;
		firstMouse = false;
	}


	float xoffset = xpos - lastX;//offset n偏移，位移，补偿
	float yoffset = lastY - ypos;//注意着里是相反的，因为y坐标是从底部往顶部依次增大的
	/*
	* 视口和鼠标回调是两个坐标系统
	* 1. glViewport 用的：OpenGL 渲染侧的视口坐标
	* 	glViewport(x, y, width, height) 里的 (x, y)是视口的左下角 坐标，这是 OpenGL 渲染管线的规定：
	* 
	* 	- 原点在视口左下角
	* 	- y 轴从下往上递增
	* 	- 用途：把归一化设备坐标（NDC， - 1~1）映射到窗口像素坐标，属于渲染输出的坐标体系
	* 
	* 2. 鼠标回调里的：GLFW 窗口输入坐标
	* 
	* 	mouse_callback 里的 xpos、ypos是窗口系统的屏幕输入坐标 ，由操作系统和 GLFW 定义：
	* 
	* 	- 原点在窗口左上角
	* 	- y 轴从上往下递增
	* 	- 用途：描述鼠标指针在窗口里的位置，属于输入事件的坐标体系
	* 
	* 3. 为什么两套不统一
	* 
	* 	这是历史习惯差异：
	* 
	* 	- 桌面窗口系统（Windows、X11 等）从早年就沿用 左上角为原点 的屏幕坐标，所有鼠标、窗口位置都按这个规则来；
	* 	- OpenGL 遵循数学坐标系的习惯，y 轴向上、左下角为原点，和数学里的笛卡尔坐标系一致。
	* 
	* 	两者一个管输入、一个管渲染，本身互不干涉。
	*/
	lastX = xpos;
	lastY = ypos;
	float sensitivity = 0.05f;//sensitivity 灵敏度
	xoffset *= sensitivity;
	yoffset *= sensitivity;


	//接下来把偏移量加到全局变量上
	yaw += xoffset;
	pitch += yoffset;

	/*给摄像机加一些限制，就是限制旋转角度，对于俯仰角，要让用户不能看向高于89度的地方（在90度视角会发生逆转，
	* 所以把89度作为极限）同样也不允许小于-89度
	* 偏航角不做限制
	*/
	if (pitch > 89.0f)
		pitch = 89.0f;
	if (pitch < -89.0f)
		pitch = -89.0f;

	//通过俯仰角和偏航角计算得到真正的方向向量
	glm::vec3 front;
	front.x = cos(glm::radians(pitch)) * cos(glm::radians(yaw));
	front.y = sin(glm::radians(pitch));
	front.z = cos(glm::radians(pitch)) * sin(glm::radians(yaw));
	cameraFront = glm::normalize(front);



}


// yoffset：滚轮纵向滚动，最常用；向上滚一般为正
// xoffset：部分鼠标支持横向滚轮
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset)
{
	//if (fov >= 1.0f && fov <= 45.0f)
	//	fov -= yoffset;
	//if (fov <= 1.0f)
	//	fov = 1.0f;
	//if (fov >= 45.0f)
	//	fov = 45.0f;

	/*glm::clamp(fov, 1.0f, 45.0f);
	* clamp动词，夹住，限定范围
	* 作用：把第一个输入的值强制限制在最小值和最大值之间
	* 1.0f：下限，如果 fov 比它小，结果就取 1.0f
	* 45.0f：上限，如果 fov 比它大，结果就取 45.0f
	* 在范围内不变
	*/

	fov -= yoffset;
	fov = glm::clamp(fov, 1.0f, 45.0f);
}