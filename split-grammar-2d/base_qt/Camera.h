#pragma once

class Camera
{
public:
	Camera();

	void setWindowSize(int w, int h);
	void mouseDown(int cx, int cy);
	void rotate(int x, int y);
	void zoom(int x, int y);
	void mouseUp();

	//NewImplemention
	/*glm::vec3 camCoords = glm::vec3(0.0, 0.0, 1.0);
	bool camRot = false;
	glm::vec2 camOrigin;
	glm::vec2 mouseOrigin;

	void scrollCallback(GLFWwindow* w, double x, double y);
	void keyCallback(GLFWwindow* w, int key, int sc, int action, int mode);
	void mouseButtonCallback(GLFWwindow* w, int b, int action, int mode);
	void cursorPosCallback(GLFWwindow* w, double xp, double yp);*/

private:
	void qmul(double r[], const double p[], const double q[]);
	void qrot(double r[], double q[]);

private:
	int w;
	int h;
	int cx;
	int cy;
	double cq[4];
	double tq[4];

public:
	double rt[16];
	double z;
	double x; //d
	double y; //d
};
