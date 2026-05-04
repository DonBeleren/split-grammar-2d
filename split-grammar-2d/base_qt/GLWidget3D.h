#pragma once

#include "gl_core_3_3.h"
#include <QGLWidget>
#include <QMouseEvent>
#include <QKeyEvent>
#include "Camera.h"
#include <QVector3D>
#include <vector>
#include <memory>
#include <glm/gtc/type_ptr.hpp>

#include "WallMesh.hpp"


using namespace std;

class GLWidget3D : public QGLWidget
{
public:
	GLWidget3D(const QGLFormat& fmt);
	~GLWidget3D();

	void loadScene(int meshSelect);

	//Reading File and Functions
	void readTxt(const QString& filename);

protected:
	void initializeGL();
	void resizeGL(int width, int height);
	void paintGL();
	void mousePressEvent(QMouseEvent *e) override ;
	void mouseMoveEvent(QMouseEvent *e) override;
	void mouseReleaseEvent(QMouseEvent *e) override;
	void keyReleaseEvent(QKeyEvent *e) override;
	void wheelEvent(QWheelEvent *e) override;


	std::vector<string> txtFile;

private:
	bool txtWasRead = false;

	GLuint wallShader;

	GLuint uniXform1;
	GLuint uniDepth;

	GLuint uniColorWall;
	GLuint uniColorOutline;
	GLuint uniColorMode;
	GLuint uniTexMode;

	GLint tex_unit_location[5];

	Camera camera;
	std::unique_ptr<WallMesh> wall_mesh;
};

