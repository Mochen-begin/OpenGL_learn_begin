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
	//VBO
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
	/*
	* 对我们来说比较重要的总共有5个不同的坐标系统：
	*
	* 局部空间(Local Space，或者称为物体空间(Object Space))
	* 世界空间(World Space)
	* 观察空间(View Space，或者称为视觉空间(Eye Space))是从摄像机视角所观察到的空间
	* 裁剪空间(Clip Space)
	* 屏幕空间(Screen Space)
	* 
	* 在一个顶点着色器运行的最后，OpenGL期望所有的坐标都能落在一个特定的范围内，
	* 且任何在这个范围之外的点都应该被裁剪掉(Clipped)。
	* 被裁剪掉的坐标就会被忽略，所以剩下的坐标就将变为屏幕上可见的片段。
	*/

	/*
	* 我们自定义的顶点坐标起始于局部空间，
	* 然后会经过  ->局部坐标->世界坐标->观察坐标->剪切坐标->屏幕坐标
	*/
	/*MVP图形变换矩阵
	* M:Model Matrix模型矩阵，将物体从局部空间变换到世界空间的位置
	* V:View Matrix观察矩阵，将场景平移/旋转使得把场景变换到摄像机的前方,作用对象是世界场景，不是摄像机
	* P:Projection Matrix投影矩阵，指定一个范围坐标，接着把范围内的坐标压缩到标准空间的坐标
	* 所有在范围外的坐标不会被映射到在-1.0到1.0的范围之间，所以会被裁剪掉。
	* 在上面这个投影矩阵所指定的范围内，坐标(1250, 500, 750)将是不可见的，
	* 这是由于它的x坐标超出了范围，它被转化为一个大于1.0的标准化设备坐标，所以被裁剪掉了。
	*/
	/*
	* 一旦所有顶点被变换到裁剪空间，最终的操作——透视除法(Perspective Division)将会执行，
	* 在这个过程中我们将位置向量的x，y，z分量分别除以向量的齐次w分量；
	* 透视除法是将4D裁剪空间坐标变换为3D标准化设备坐标的过程。
	* 这一步会在每一个顶点着色器运行的最后被自动执行。
	*/
	/*正射投影矩阵
	* 正射投影矩阵定义了一个类似立方体的平截头箱
	* 它由宽、高、近(Near)平面和远(Far)平面所指定。
	* 任何出现在近平面之前或远平面之后的坐标都会被裁剪掉。
	* 正射平截头体直接将平截头体内部的所有坐标映射为标准化设备坐标，
	* 因为每个向量的w分量都没有进行改变；如果w分量等于1.0，透视除法则不会改变这个坐标。
	*
	*/

	//相机 View 空间：Y 向上，看向 Z 负半轴

	/*glm::ortho(0.0f, 800.0f, 0.0f, 600.0f, 0.1f, 100.0f);
	* **ortho = orthographic**，中文：**正交**
	* 
	* 函数原型：
	
	template<typename T>
	GLM_FUNC_DECL mat4 ortho(T left, T right, T bottom, T top, T near, T far);
	
	*
	* 参数1，2是裁剪平面的左右，就是x的范围
	* 参数3，4是裁剪平面的上和下，就是y的范围
	* 参数5，6是可视区域近平面的 z 坐标（沿 -Z 方向的距离值，写正数），
	* 参5是近平面，参六是远平面，glm生成矩阵的时候会自动转化为 -0.1 ---  -100之间压缩的矩阵
	* 生成一个**4x4 正交投影矩阵**，把世界坐标范围 `x:[0,800], y:[0,600], z:[0.1,100]`
	* 
	*/
	//创建一个正射投影矩阵：
	glm::ortho(0.0f, 800.0f, 0.0f, 600.0f, 0.1f, 100.0f);

	
	//透视投影和正交投影等相关数学概念可以看闫令琪老师的games101  https://www.bilibili.com/video/BV1X7411F744/?spm_id_from=333.337.search-card.all.click
	
	/*glm::perspective(glm::radians(45.0f), (float)width / (float)height, 0.1f, 100.0f);
	* perspective透视；透视法；透视投影
	* 参数一：张角fov,也是视野如果想要一个真实的观察效果，它的值通常设置为45.0f，弧度制
	* 但是不同风格的第一人称游戏可能视角会更大一点
	* 
	* 参数二：宽高比（视锥的）
	* 
	* 参数三和四和刚刚的正射投影矩阵一样
	* 
	* 当你把透视矩阵的 near 值设置太大时（如10.0f），
	* OpenGL会将靠近摄像机的坐标（在0.0f和10.0f之间）都裁剪掉，
	* 这会导致一个你在游戏中很熟悉的视觉效果：在太过靠近一个物体的时候你的视线会直接穿过去。
	*/
	//创建一个透视矩阵
	float width1=800.0f, height1=600.0f;//视锥真正的范围是通过fov和远近平面计算的，这里只是初始化数据
	glm::mat4 proj = glm::perspective(glm::radians(45.0f), (float)width1 / (float)height1, 0.1f, 100.0f);
	/*
	* 因为正射投影没有使用透视，远处的物体不会显得更小，所以产生奇怪的视觉效果。
	* 由于这个原因，正射投影主要用于二维渲染以及一些建筑或工程的程序，
	* 在这些场景中我们更希望顶点不会被透视所干扰。
	*/
	//Vclip=Mprojection⋅Mview⋅Mmodel⋅Vlocal
	/*
	* 顶点着色器的输出要求所有的顶点都在裁剪空间内，这正是我们刚才使用变换矩阵所做的。
	* OpenGL然后对裁剪坐标执行透视除法从而将它们变换到标准化设备坐标。
	* OpenGL会使用glViewPort内部的参数来将标准化设备坐标映射到屏幕坐标，
	* 每个坐标都关联了一个屏幕上的点（在我们的例子中是一个800x600的屏幕）。
	* 这个过程称为视口变换。（OpenGL是一个右手坐标系）
	*/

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
	while (!glfwWindowShouldClose(window))
	{
		glfwPollEvents();
		processKey(window);
		glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);//开启Z_Buffer后要清理Z_Buffer


		glUseProgram(program0);
		glBindVertexArray(VAO);
		glUniform1i(glGetUniformLocation(program0, "texture1"), 0);
		glUniform1i(glGetUniformLocation(program0, "texture2"), 1);
		//modelMat//角度正负：正角度 = 逆时针，负角度 = 顺时针
		
		glm::mat4 viewMat(1.0f);
		viewMat = glm::translate(viewMat, glm::vec3(0.0f, 0.0f, -3.0f));
		glUniformMatrix4fv(glGetUniformLocation(program0, "viewMat"), 1, GL_FALSE, glm::value_ptr(viewMat));
		glm::mat4 projectionMat(1.0f);
		projectionMat = glm::perspective(glm::radians(45.0f), 800.0f / 600.0f, 0.1f, 100.0f);
		glUniformMatrix4fv(glGetUniformLocation(program0, "projectionMat"), 1, GL_FALSE, glm::value_ptr(projectionMat));

		for (int i = 0; i < 10; i++)
		{
			glm::mat4 modelMat(1.0f);
			modelMat = glm::translate(modelMat, cubePositions[i]);
			float angle = 20.0f * i;
			modelMat = glm::rotate(modelMat, (float)glfwGetTime()+angle, glm::vec3(1.0f, 0.3f, 0.5f));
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
}
void processKey(GLFWwindow* window)
{
	if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
	{
		glfwSetWindowShouldClose(window, true);
	}
}