#include <iostream>
#include <string>    //d
#include <fstream>   //d
#include <sstream>   //d 

#define GLM_FORCE_RADIANS
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "GLWidget3D.h"
#include "util.hpp"
#include "MainWindow.h"




GLWidget3D::GLWidget3D(const QGLFormat& fmt) : QGLWidget(fmt) {
	wallShader = 0;
	uniXform1 = 0;
}
GLWidget3D::~GLWidget3D() {
	if (wallShader) { glDeleteProgram(wallShader); wallShader = 0; }
}

/**
 * This event handler is called when the mouse press events occur.
 */
void GLWidget3D::mousePressEvent(QMouseEvent *e)
{
	camera.mouseDown(e->x(), e->y());
}

/**
 * This event handler is called when the mouse release events occur.
 */
void GLWidget3D::mouseReleaseEvent(QMouseEvent *e)
{
	camera.mouseUp();
	//camera.z = camera.z + 3.0f;

	updateGL();
}

void GLWidget3D::wheelEvent(QWheelEvent *e)
{
	if (e->angleDelta().y() > 0) {
		camera.z = camera.z - 60.0f;
	}
	else if (e->angleDelta().y() < 0) {
		camera.z = camera.z + 60.0f;
	}
	updateGL(); //use?
}

void GLWidget3D::keyReleaseEvent(QKeyEvent * e)
{
	//does nothing

	/*if (e->key() == Qt::Key_S) {
		camera.z = camera.z - 3;
	}*/
}

void GLWidget3D::mouseMoveEvent(QMouseEvent *e)
{
	if (e->buttons() & Qt::LeftButton) {
		camera.rotate(e->x(), e->y());
	} else if (e->buttons() & Qt::RightButton) {
		camera.zoom(e->x(), e->y());
	}
	

	updateGL(); //use?
}

/**
 * This function is called once before the first call to paintGL() or resizeGL().
 */
void GLWidget3D::initializeGL()
{
	glEnable(GL_DEPTH_TEST);

	glClearColor(0.1, 0.2, 0.25, 1.0);

	vector<GLuint> shaders2;
	shaders2.push_back(compileShader(GL_VERTEX_SHADER, "wall_v.glsl"));
	shaders2.push_back(compileShader(GL_FRAGMENT_SHADER, "wall_f.glsl"));
	wallShader = linkProgram(shaders2);
	for (auto s = shaders2.begin(); s != shaders2.end(); ++s)
		glDeleteShader(*s);
	shaders2.clear();

	uniXform1 = glGetUniformLocation(wallShader, "xform1");
	uniDepth = glGetUniformLocation(wallShader, "depth");
	uniColorWall = glGetUniformLocation(wallShader, "colorWall");
	uniColorOutline = glGetUniformLocation(wallShader, "colorOutline");
	uniColorMode = glGetUniformLocation(wallShader, "colorMode");
	uniTexMode = glGetUniformLocation(wallShader, "texMode");
	tex_unit_location[0] = glGetUniformLocation(wallShader, "tex_unit0");
	tex_unit_location[1] = glGetUniformLocation(wallShader, "tex_unit1");
	tex_unit_location[2] = glGetUniformLocation(wallShader, "tex_unit2");
	tex_unit_location[3] = glGetUniformLocation(wallShader, "tex_unit3");
	tex_unit_location[4] = glGetUniformLocation(wallShader, "tex_unit4");

	loadScene(0);
}

/**
 * This function is called whenever the widget has been resized.
 */
void GLWidget3D::resizeGL(int width, int height)
{
	 
	height = height?height:1;

	camera.setWindowSize(width, height);
	//camera.setWindowSize(300, 300); //this doesnt make a difference

	//glViewport(0, 0, (GLint)300, (GLint)300);
	glViewport( 0, 0, (GLint)width, (GLint)height );
}

/**
 * This function is called whenever the widget needs to be painted.
 */
void GLWidget3D::paintGL()
{
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	{
		glUseProgram(wallShader);

			//colors
			//For color mode: 0,1,2 will disregard texture. 3 will then refer to texture.
			int colorMode = 0; //base sent to vertex shader
			int texMode = 0; //base sent to frag shader
				if (wall_mesh->fSplitHasBeenCalled != TRUE && wall_mesh->fSplitFloorHasBeenCalled != TRUE) { //&& wall_mesh->fSplitFloorHasBeenCalled != TRUE
					// Create view and projection matrices
					glm::mat4 proj1 = glm::perspective(glm::radians(45.0f), (float)width() / (float)height(), 0.01f, 1000.0f);
					glm::mat4 view1 = glm::translate(glm::mat4(1.0f), glm::vec3(0.0, 0.0, -camera.z));
					glm::mat4 xform1 = proj1 * view1;
					//glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
					glBindVertexArray(wall_mesh->vao1);
						glUniformMatrix4fv(uniXform1, 1, GL_FALSE, glm::value_ptr(xform1));
						glUniform1i(uniDepth, wall_mesh->depth); //retrieves the data from wall mesh for connection
						glUniform1i(uniColorMode, colorMode);
						glUniform1i(uniTexMode, texMode);
						//if (wall_mesh->fSplitHasBeenCalled == TRUE | wall_mesh->fSplitFloorHasBeenCalled == TRUE) {//the if stament is really asking if any txt was read with grammars
						//	glDrawElements(GL_TRIANGLES, 6 * wall_mesh->totalRooms, GL_UNSIGNED_INT, 0);
						//	}
						//else {  }
						glDrawElements(GL_TRIANGLES, 6 * (wall_mesh->dimX)*(wall_mesh->step) * (wall_mesh->dimY)*(wall_mesh->step), GL_UNSIGNED_INT, 0);  //was 9600 before
					glBindVertexArray(0);
				}
			colorMode = 1; //this is for drawing splitFloor
			texMode = 0;
				if (wall_mesh->fSplitFloorHasBeenCalled == TRUE) {

					glm::mat4 proj1 = glm::perspective(glm::radians(45.0f), (float)width() / (float)height(), 0.01f, 1000.0f);
					glm::mat4 view1 = glm::translate(glm::mat4(1.0f), glm::vec3(0.0, 0.0, -camera.z));
					glm::mat4 xform1 = proj1 * view1;
					//glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
					glBindVertexArray(wall_mesh->vao1);
						glUniformMatrix4fv(uniXform1, 1, GL_FALSE, glm::value_ptr(xform1));
						glUniform1i(uniDepth, wall_mesh->depth);
						glUniform3fv(uniColorWall, 3, glm::value_ptr(wall_mesh->colorWall));//this is set manually in wallMesh
						glUniform1i(uniColorMode, colorMode);
						glUniform1i(uniTexMode, texMode);
						glDrawElements(GL_TRIANGLES, 6 * wall_mesh->totalRooms, GL_UNSIGNED_INT, 0); //the if stament is really asking if split was called once
						//else { glDrawElements(GL_TRIANGLES, 6 * (wall_mesh->dimX)*(wall_mesh->step) * (wall_mesh->dimY)*(wall_mesh->step), GL_UNSIGNED_INT, 0); } //was 9600 before
					glBindVertexArray(0);
				}
			
			colorMode = 2; //this is for drawing outlines
			texMode = 0;
				if (wall_mesh->fSplitOutlineHasBeenCalled == TRUE) {
				glBindVertexArray(wall_mesh->rvao);
					glUniform1i(uniDepth, wall_mesh->depth);
					glUniform3fv(uniColorOutline, 3, glm::value_ptr(wall_mesh->colorOutline)); //this is set manually in wallMesh. 3 is the size
					glUniform1i(uniColorMode, colorMode);
					glUniform1i(uniTexMode, texMode);
					glDrawElements(GL_LINES, 8 * wall_mesh->totalRooms, GL_UNSIGNED_INT, 0);//* wall_mesh->totalRooms
				glBindVertexArray(0);
				}
			colorMode = 3; //These start to draw the versitile split  function
			texMode = 0;
			if (wall_mesh->fSplitHasBeenCalled == TRUE && wall_mesh->vaoc1 < 100) {
				glm::mat4 proj1 = glm::perspective(glm::radians(45.0f), (float)width() / (float)height(), 0.01f, 1000.0f);
				glm::mat4 view1 = glm::translate(glm::mat4(1.0f), glm::vec3(0.0, 0.0, -camera.z));
				glm::mat4 xform1 = proj1 * view1;
				//glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
				glBindVertexArray(wall_mesh->vaoc1);
					glUniformMatrix4fv(uniXform1, 1, GL_FALSE, glm::value_ptr(xform1));
					glUniform1i(uniDepth, wall_mesh->depth);
					glUniform1i(uniColorMode, colorMode);
					glUniform1i(uniTexMode, texMode);
					glDrawElements(GL_TRIANGLES, 6 * wall_mesh->totalRooms, GL_UNSIGNED_INT, 0);// * wall_mesh->totalRooms
				glBindVertexArray(0);
			}
			//textured cells - one draw call per material slot
			if (wall_mesh->fSplitHasBeenCalled == TRUE) {
				glm::mat4 proj1 = glm::perspective(glm::radians(45.0f), (float)width() / (float)height(), 0.01f, 1000.0f);
				glm::mat4 view1 = glm::translate(glm::mat4(1.0f), glm::vec3(0.0, 0.0, -camera.z));
				glm::mat4 xform1 = proj1 * view1;

				for (int slot = 0; slot < 5; slot++) {
					if (wall_mesh->materialVAO[slot] == 0 || wall_mesh->texCount[slot] == 0) continue;

					glActiveTexture(GL_TEXTURE0 + slot);
					glBindTexture(GL_TEXTURE_2D, wall_mesh->texture[slot]);
					if (tex_unit_location[slot] >= 0) {
						glUniform1i(tex_unit_location[slot], slot);
					}

					glUniform1i(uniColorMode, 7);
					glUniform1i(uniTexMode, slot + 1);
					glUniform1i(uniDepth, wall_mesh->depth);
					glUniformMatrix4fv(uniXform1, 1, GL_FALSE, glm::value_ptr(xform1));

					glBindVertexArray(wall_mesh->materialVAO[slot]);
					glDrawElements(GL_TRIANGLES, wall_mesh->texCount[slot], GL_UNSIGNED_INT, 0);
					glBindVertexArray(0);
				}
			}
			
			
				
		glUseProgram(0);


	}
	
	update();// updates 30 fps
}

/**
 * Load Vertice and create the corresponding VAO.
 */
void GLWidget3D::loadScene(int meshSelect)
{
	if (meshSelect == 0) {
		wall_mesh.reset(new WallMesh());
	}
}

void GLWidget3D::readTxt(const QString & filename)
{
	string line;
	ifstream myfile(filename.toStdString());
	if (myfile.is_open())
	{
		while (getline(myfile, line))
		{
			txtFile.push_back(line);
		}
		myfile.close();
		wall_mesh->readWallTxt(txtFile);
	}
}

