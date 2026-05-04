#include "WallMesh.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
#include <array>

#include <cmath>
#include <cstdio>

#include "stb_image.h"
#include "stb_image_write.h"
using namespace std;
using namespace glm;





// Constructor - load mesh from file
WallMesh::WallMesh() {
	minBB1 = vec3(numeric_limits<float>::max());
	maxBB1 = vec3(numeric_limits<float>::lowest());

	vao1 = 0;
	ebo1 = 0;
	vbuf1 = 0;
	wArraySize = 0;

	dimX = 40; dimY = 40;
	loadVertice(dimX, dimY);
	colorWall = vec3(0.7f, 0.04f, 0.1f); //rgb
	colorOutline = vec3(0.9f, 0.3f, 0.1f);
	readingInTextures();
}

WallMesh::~WallMesh() {
	if (vao1) { glDeleteVertexArrays(1, &vao1); vao1 = 0; }
	if (ebo1) { glDeleteBuffers(1, &ebo1); ebo1 = 0; }
	if (vbuf1) { glDeleteBuffers(1, &vbuf1); vbuf1 = 0; }

	if (rvao) { glDeleteVertexArrays(1, &rvao); rvao = 0; }
	if (rvbo) { glDeleteBuffers(1, &rvbo); rvbo = 0; }

	GLuint vaocs[4] = { vaoc1, vaoc2, vaoc3, vaoc4 };
	GLuint vbocs[4] = { vboc1, vboc2, vboc3, vboc4 };
	for (int i = 0; i < 4; i++) {
		if (vaocs[i]) glDeleteVertexArrays(1, &vaocs[i]);
		if (vbocs[i]) glDeleteBuffers(1, &vbocs[i]);
	}
	vaoc1 = vaoc2 = vaoc3 = vaoc4 = 0;
	vboc1 = vboc2 = vboc3 = vboc4 = 0;

	if (vbufTex) { glDeleteBuffers(1, &vbufTex); vbufTex = 0; }
	for (int i = 0; i < 5; i++) {
		if (materialVAO[i]) { glDeleteVertexArrays(1, &materialVAO[i]); materialVAO[i] = 0; }
		if (materialEBO[i]) { glDeleteBuffers(1, &materialEBO[i]); materialEBO[i] = 0; }
		if (texture[i]) { glDeleteTextures(1, &texture[i]); texture[i] = 0; }
	}
}


void WallMesh::loadVertice(int width, int height) {
	// Release resources
	release();
	step = 1; //this multiplies the amount of vertice being generated
	float i; float j;
	for (j = 0; j < height; j+=1/step) {//j = j + (40/(float)height)
		for (i = 0; i < width; i+=1/step) {
			glm::vec2 position = glm::vec2(i - (float)width/2, -j + (float)height/2 );//(float)width (float)height
			glm::vec2 uv = glm::vec2(i / (float)width, j / (float)height);//glm::vec2(i / 100.0f, j / 100.0f);
			w.wallPos = position;
			w.wallNorm = uv;
			wallCoordinates.push_back(w);
		}
	}

	wArraySize = wallCoordinates.size();
	for (j = 0; j < height*step - 1; j++) {
		for (i = 0; i < width*step - 1; i++) {
			wallIndices.push_back(i + 0 + j * width*step);
			wallIndices.push_back(i + 1 + j * width*step);
			wallIndices.push_back(i + width * step + 1 + j * width*step);
			wallIndices.push_back(i + width * step + 1 + j * width*step);
			wallIndices.push_back(i + width * step + j * width*step);
			wallIndices.push_back(i + 0 + j * width*step);
		}
	}
	indice = 0;
	makeVertexArrayObj(); //this sets up the connect of vao1 and ebo1
	makeVertexArrayContour(); //this sets up the connect of vao1 and rvbo

	


}


void WallMesh::makeVertexArrayObj() {
	// Load vertices into OpenGL
	glGenVertexArrays(1, &vao1);
	glBindVertexArray(vao1);

	glGenBuffers(1, &vbuf1);
	glBindBuffer(GL_ARRAY_BUFFER, vbuf1);
	glBufferData(GL_ARRAY_BUFFER, wallCoordinates.size() * sizeof(wallCoordinates[0]), wallCoordinates.data(), GL_STATIC_DRAW); //send the data

	glEnableVertexAttribArray(0); //size may need to be 3 instead of 2
	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(WallStruct), NULL); //0 is location 1
	glEnableVertexAttribArray(1); //1 is location2
	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(WallStruct), (GLvoid*)offsetof(WallStruct, wallNorm)); //(GLvoid*)sizeof(vec3)

	glGenBuffers(1, &ebo1);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo1); //element array buffer gives the order for the vertices
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, wallIndices.size() * sizeof(wallIndices[0]), wallIndices.data(), GL_STATIC_DRAW);

	glBindVertexArray(NULL);
	glBindBuffer(GL_ARRAY_BUFFER, NULL);

}


// Release resources
void WallMesh::release() {
	minBB1 = vec3(numeric_limits<float>::max());
	maxBB1 = vec3(numeric_limits<float>::lowest());

	if (vao1) { glDeleteVertexArrays(1, &vao1); vao1 = 0; }
	if (vbuf1) { glDeleteBuffers(1, &vbuf1); vbuf1 = 0; }
	wArraySize=0;

}

void WallMesh::readWallTxt(const std::vector<std::string>& text)
{
	ifStreamCustom(text);
}



//grammars
void WallMesh::fSplit()
{
	//Scope for layers
	verticePerRow = dimX * step;
	verticePerColumn = dimY * step;

	for (int k = 0; k <2 ; k++) {//the three should be the total number of layers in txt file
		
		//this is needed to tell the draw call how many triangles to draw.
		if (k == 0) {//this is layer 0, sets up the hiearchy for future
			char type = fSplitParameters[k].splitType;
			//totalRooms = totalRooms + (fSplitParameters[k].numSplits + 1);
			if (type == 'x') {//origin column hierarchy

				for (int n = 0; n < 3; n++) {//splits within first split call function
					if (n > fSplitParameters[k].numSplits - 1) { split = (float)1 - fSplitParameters[k].split[n - 1] - fSplitParameters[k].split[n - 2]; }
					else { split = fSplitParameters[k].split[n]; }
					verticePerRoomX[0][n] = round((verticePerRow-1) * split);//minus one in numeraor may need to be times by the steps
					verticePerRoomY[0][n] = verticePerColumn-1;

					if (verticeOffsetX == 0) { columnOffset = 0; }//first loop
					else { columnOffset = verticeOffsetX; }//every other loop
					
					//format (X "ChangeValue" for Column + Y "ChangeValue" for Column + Column Move Over)
					newWallIndices0.push_back((0)                                                                   + (columnOffset));
					newWallIndices0.push_back((0 + verticePerRoomX[0][n])                                           + (columnOffset));
					newWallIndices0.push_back((0 + verticePerRoomX[0][n]) + (verticePerRoomY[0][n] * verticePerRow) + (columnOffset));
					newWallIndices0.push_back((0 + verticePerRoomX[0][n]) + (verticePerRoomY[0][n] *verticePerRow) + (columnOffset));
					newWallIndices0.push_back((0)                          + (verticePerRoomY[0][n] *verticePerRow) + (columnOffset));
					newWallIndices0.push_back((0)                                                                  + (columnOffset));

					verticeOffsetX = verticePerRoomX[0][n] + verticeOffsetX; //this adds the verticePerRoomX each time to start at the right value.

					//loadVertice(-verticePerRow / 2, verticePerColumn / 2, -verticePerRow / 2 + verticePerRoomX[0][n] + columnOffset , verticePerColumn / 2 - verticePerRoomY[0][n], 0);
				}
				
				
				
			}
			else if (type == 'y'){//origin floor hierarchy

				for (int n = 0; n < 3; n++) {//actually its the numbero f rooms//splits within first split call function
					if (n > fSplitParameters[k].numSplits - 1) { split = (float)1 - fSplitParameters[k].split[n-1] -fSplitParameters[k].split[n-2]; }
					else{ split = fSplitParameters[k].split[n];}
					verticePerRoomX[0][n] = verticePerRow-1;
					verticePerRoomY[0][n] = verticePerColumn * split;//minus one in numeraor may need to be times by the steps
					
					if (verticeOffsetY == 0) { floorOffset = 0; }
					else { floorOffset = (verticeOffsetY) * (verticePerRow); }

					//format (X "ChangeValue" for Floor + Y "ChangeValue" for Floor + Floor Move Down)
					newWallIndices0.push_back((0)                                                                  +(floorOffset));
					newWallIndices0.push_back((0 + verticePerRoomX[0][n])                                          +(floorOffset));
					newWallIndices0.push_back((0 + verticePerRoomX[0][n]) + (verticePerRoomY[0][n] * verticePerRow)+(floorOffset));
					newWallIndices0.push_back((0 + verticePerRoomX[0][n]) + (verticePerRoomY[0][n] * verticePerRow)+(floorOffset));
					newWallIndices0.push_back((0)                         + (verticePerRoomY[0][n] * verticePerRow)+(floorOffset));
					newWallIndices0.push_back((0)                                                                  +(floorOffset));
					
					verticeOffsetY = verticePerRoomY[0][n] +verticeOffsetY; //this offset is for floors

					
				}
				//misc texture code
				//loadVertice(-verticePerRow / 2, verticePerColumn / 2, -verticePerRow / 2 + verticePerRoomX[0][0], verticePerColumn / 2 - verticePerRoomY[0][0] + floorOffset, 0);
				//loadVertice(-verticePerRow / 2, verticePerColumn / 2, -verticePerRow / 2 + verticePerRoomX[0][1], verticePerColumn / 2 - verticePerRoomY[0][1] + floorOffset, 1);
				//loadVertice(-verticePerRow / 2, verticePerColumn / 2, -verticePerRow / 2 + verticePerRoomX[0][2], verticePerColumn / 2 - verticePerRoomY[0][2] + floorOffset, 2);
				
			}
			else { }
			totalRooms = 3;
			makeVertexArrayColors(0);
			glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, vboc1);
			glBufferData(GL_ELEMENT_ARRAY_BUFFER, newWallIndices0.size() * sizeof(newWallIndices0[0]), newWallIndices0.data(), GL_STATIC_DRAW);

		}
		else if(k == 1) {//layer 1

			//create loop for all the splits (floor by floor) | (column by column)
			//this should scan for any F1, F2 since there was an F1,F2 in the curlyBrace of layer 0
			
			
				//make multiple arrays to represent rooms within a floor

				//currentRooms = fSplitParameters[f].splitNum; //this is the number of splits for the floors
			fSplitOutlineHasBeenCalled = TRUE;
			roomOutlineIndice.clear();
			
			for (int f = 0; f < totalRooms; f++) { //loops floors/columns a.k.a what whas my previous number of floors|columns.
				char type = fSplitParameters[1+f].splitType;
				verticeOffsetX = 0; //to clear from layer 0 as well as each floor from eachother on layer 1
				verticeOffsetY = 0;//to clear from layer 0	
				if (type == 'x') {
					for (int n = 0; n < 3; n++) {//loop splits
						//totalRooms = totalRooms + (fSplitParameters[k+f].numSplits + 1);

						if (n > fSplitParameters[1+f].numSplits - 1) { split = (float)1 - fSplitParameters[1+f].split[n - 1] - fSplitParameters[1+f].split[n - 2]; }
						else { split = fSplitParameters[1+f].split[n]; }

						verticePerRoomX[1][n] = round((verticePerRoomX[0][n] *split));
						verticePerRoomY[1][n] = verticePerRoomY[0][f];

						if (verticeOffsetX == 0) { columnOffset = 0; }//first loop
						else { columnOffset = verticeOffsetX; }//every other loop

						/*if (verticeOffsetY == 0) { floorOffset = 0; }
						else { floorOffset = (verticeOffsetY) * (verticePerRow); }*/
						
						newWallIndices1.push_back(newWallIndices0[6*f]					 							            	 	     + columnOffset );//+floorOffset
						newWallIndices1.push_back((newWallIndices0[6*f] + verticePerRoomX[1][n])											 + columnOffset );
						newWallIndices1.push_back((newWallIndices0[6*f] + verticePerRoomX[1][n]) + (verticePerRoomY[1][n] *verticePerRow)  + columnOffset);
						newWallIndices1.push_back((newWallIndices0[6*f] + verticePerRoomX[1][n]) + (verticePerRoomY[1][n] * verticePerRow) + columnOffset);
						newWallIndices1.push_back(newWallIndices0[6*f]                        + (verticePerRoomY[1][n] * verticePerRow) + columnOffset);
						newWallIndices1.push_back(newWallIndices0[6*f]												                  + columnOffset);
						/*newWallIndices1.push_back(0 + columnOffset);
						newWallIndices1.push_back((0 + verticePerRoomX[1][n]) + columnOffset);
						newWallIndices1.push_back((0 + verticePerRoomX[1][n]) + (verticePerRoomY[1][n] * verticePerRow) + columnOffset);
						newWallIndices1.push_back((0 + verticePerRoomX[1][n]) + (verticePerRoomY[1][n] * verticePerRow) + columnOffset);
						newWallIndices1.push_back(0 + (verticePerRoomY[1][n] * verticePerRow) + columnOffset);
						newWallIndices1.push_back(0 + columnOffset); */
						/*newWallIndices1.push_back((0) + (columnOffset));
						newWallIndices1.push_back((0 + verticePerRoomX[0]) + (columnOffset));
						newWallIndices1.push_back((0 + verticePerRoomX[0]) + (verticePerRoomY[0] * verticePerRow) + (columnOffset));
						newWallIndices1.push_back((0 + verticePerRoomX[0]) + (verticePerRoomY[0] *verticePerRow) + (columnOffset));
						newWallIndices1.push_back((0) + (verticePerRoomY[0] *verticePerRow) + (columnOffset));
						newWallIndices1.push_back((0) + (columnOffset));*/

						verticeOffsetX = (verticePerRoomX[1][n]-1) + verticeOffsetX; //this offset is for floors

						//foroutline
						roomOutlineIndice.push_back(newWallIndices1[0 + 18*f + 6 * n]);
						roomOutlineIndice.push_back(newWallIndices1[1 + 18*f + 6 * n]);
						roomOutlineIndice.push_back(newWallIndices1[1 + 18*f + 6 * n]);
						roomOutlineIndice.push_back(newWallIndices1[2 + 18*f + 6 * n]);
						roomOutlineIndice.push_back(newWallIndices1[2 + 18*f + 6 * n]);
						roomOutlineIndice.push_back(newWallIndices1[4 + 18*f + 6 * n]);
						roomOutlineIndice.push_back(newWallIndices1[4 + 18*f + 6 * n]);
						roomOutlineIndice.push_back(newWallIndices1[5 + 18*f + 6 * n]);
					}
				}
				else if (type == 'y') {
				}
				else { }
				
				

				
			}
			
			glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, rvbo);
			glBufferData(GL_ELEMENT_ARRAY_BUFFER, roomOutlineIndice.size() * sizeof(roomOutlineIndice[0]), roomOutlineIndice.data(), GL_STATIC_DRAW);
			newWallIndicesColor1.push_back(newWallIndices1[6]);
			newWallIndicesColor1.push_back(newWallIndices1[7]);
			newWallIndicesColor1.push_back(newWallIndices1[8]);
			newWallIndicesColor1.push_back(newWallIndices1[9]);
			newWallIndicesColor1.push_back(newWallIndices1[10]);
			newWallIndicesColor1.push_back(newWallIndices1[11]);
			makeVertexArrayColors(1); //the other colors
			glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, vboc2);
			glBufferData(GL_ELEMENT_ARRAY_BUFFER, newWallIndicesColor1.size() * sizeof(newWallIndicesColor1[0]), newWallIndicesColor1.data(), GL_STATIC_DRAW);
			newWallIndicesColor2.push_back(newWallIndices1[18]);
			newWallIndicesColor2.push_back(newWallIndices1[19]);
			newWallIndicesColor2.push_back(newWallIndices1[20]);
			newWallIndicesColor2.push_back(newWallIndices1[21]);
			newWallIndicesColor2.push_back(newWallIndices1[22]);
			newWallIndicesColor2.push_back(newWallIndices1[23]);
			makeVertexArrayColors(2); //the other colors
			glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, vboc3);
			glBufferData(GL_ELEMENT_ARRAY_BUFFER, newWallIndicesColor2.size() * sizeof(newWallIndicesColor2[0]), newWallIndicesColor2.data(), GL_STATIC_DRAW);
			newWallIndicesColor3.push_back(newWallIndices1[30]);
			newWallIndicesColor3.push_back(newWallIndices1[31]);
			newWallIndicesColor3.push_back(newWallIndices1[32]);
			newWallIndicesColor3.push_back(newWallIndices1[33]);
			newWallIndicesColor3.push_back(newWallIndices1[34]);
			newWallIndicesColor3.push_back(newWallIndices1[35]);
			makeVertexArrayColors(3); //the other colors
			glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, vboc4);
			glBufferData(GL_ELEMENT_ARRAY_BUFFER, newWallIndicesColor3.size() * sizeof(newWallIndicesColor3[0]), newWallIndicesColor3.data(), GL_STATIC_DRAW);

			totalRooms = 9;
			glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, vboc1);
			glBufferData(GL_ELEMENT_ARRAY_BUFFER, newWallIndices1.size() * sizeof(newWallIndices1[0]), newWallIndices1.data(), GL_STATIC_DRAW);

		}
	}

	buildTexturedCells();
}



void WallMesh::fSplitFloor(int floor, int rooms) //this is for spliting a floor into rooms.
{
	fSplitFloorHasBeenCalled = TRUE;
	currentFloor = floor;
	currentRooms = rooms;

	verticePerRow = dimX*step; //*step
	verticePerColumn = dimY*step; //*step

	verticePerRoomX_Floor = ((verticePerRow - 1) / rooms);
	verticePerRoomY_Floor = ((verticePerColumn-1)/numFloors)+1;//this is only in a vertical line downward. Its the change +1 to include start.

	verticePerFloor= (verticePerRow * (verticePerRoomY_Floor -1));
	
	for (int i = 0; i < rooms; i++) {//before: i < verticePerRow - 1

		newWallIndices.push_back((i * verticePerRoomX_Floor)             +                           (verticePerFloor * (floor-1)));
		newWallIndices.push_back((i * verticePerRoomX_Floor + verticePerRoomX_Floor) +                     (verticePerFloor * (floor-1)));
		newWallIndices.push_back((i * verticePerRoomX_Floor + verticePerRoomX_Floor) + (verticePerFloor) + (verticePerFloor * (floor-1)));
		newWallIndices.push_back((i * verticePerRoomX_Floor + verticePerRoomX_Floor) + (verticePerFloor) + (verticePerFloor * (floor-1)));
		newWallIndices.push_back((i * verticePerRoomX_Floor)                   + (verticePerFloor) + (verticePerFloor * (floor-1)));
		newWallIndices.push_back((i * verticePerRoomX_Floor)                                       + (verticePerFloor * (floor-1)));

	}

	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo1);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, newWallIndices.size() * sizeof(newWallIndices[0]), newWallIndices.data(), GL_STATIC_DRAW);
	
	totalRooms = totalRooms + rooms;// placed here for newWallIndices debug
	fSplitOutlineHasBeenCalled = TRUE;
	roomOutline();

}

void WallMesh::roomOutline() {

	//outline
	for (int i = 0; i < currentRooms; i++) {//before: i < verticePerRow - 1
		roomOutlineIndice.push_back((i * verticePerRoomX_Floor) +                                        (verticePerFloor * (currentFloor - 1)));
		roomOutlineIndice.push_back((i * verticePerRoomX_Floor + verticePerRoomX_Floor) +                   (verticePerFloor * (currentFloor - 1)));
		roomOutlineIndice.push_back((i * verticePerRoomX_Floor + verticePerRoomX_Floor) +                   (verticePerFloor * (currentFloor - 1)));
		roomOutlineIndice.push_back((i * verticePerRoomX_Floor + verticePerRoomX_Floor) + (verticePerFloor)+(verticePerFloor * (currentFloor - 1)));
		roomOutlineIndice.push_back((i * verticePerRoomX_Floor + verticePerRoomX_Floor) + (verticePerFloor)+(verticePerFloor * (currentFloor - 1)));
		roomOutlineIndice.push_back((i * verticePerRoomX_Floor) +                      (verticePerFloor)+(verticePerFloor * (currentFloor - 1)));
		roomOutlineIndice.push_back((i * verticePerRoomX_Floor) +                      (verticePerFloor)+(verticePerFloor * (currentFloor - 1)));
		roomOutlineIndice.push_back((i * verticePerRoomX_Floor) +                                       +(verticePerFloor * (currentFloor - 1)));
	}

	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, rvbo);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, roomOutlineIndice.size() * sizeof(roomOutlineIndice[0]), roomOutlineIndice.data(), GL_STATIC_DRAW);
}

void WallMesh::makeVertexArrayContour() {
	// Load vertices into OpenGL
	glGenVertexArrays(1, &rvao);
	glBindVertexArray(rvao);

	glBindBuffer(GL_ARRAY_BUFFER, vbuf1);

	glEnableVertexAttribArray(0); //size may need to be 3 instead of 2
	glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(WallStruct), NULL);
	glEnableVertexAttribArray(1);
	glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(WallStruct), (GLvoid*)offsetof(WallStruct, wallNorm)); //(GLvoid*)sizeof(vec3)

	glGenBuffers(1, &rvbo);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, rvbo); //element array buffer gives the order for the vertices

	glBindVertexArray(NULL);
	glBindBuffer(GL_ARRAY_BUFFER, NULL);

}

void WallMesh::makeVertexArrayColors(int whichColor) {
	if (whichColor == 0) {
		// Load vertices into OpenGL
		glGenVertexArrays(1, &vaoc1);
		glBindVertexArray(vaoc1);

		glBindBuffer(GL_ARRAY_BUFFER, vbuf1);

		glEnableVertexAttribArray(0); //size may need to be 3 instead of 2
		glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(WallStruct), NULL);
		glEnableVertexAttribArray(1);
		glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(WallStruct), (GLvoid*)offsetof(WallStruct, wallNorm)); //(GLvoid*)sizeof(vec3)

		glGenBuffers(1, &vboc1);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, vboc1); //element array buffer gives the order for the vertices

		glBindVertexArray(NULL);
		glBindBuffer(GL_ARRAY_BUFFER, NULL);
	}
	else if (whichColor == 1) {
		// Load vertices into OpenGL
		glGenVertexArrays(1, &vaoc2);
		glBindVertexArray(vaoc2);

		glBindBuffer(GL_ARRAY_BUFFER, vbuf1);

		glEnableVertexAttribArray(0); //size may need to be 3 instead of 2
		glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(WallStruct), NULL);
		glEnableVertexAttribArray(1);
		glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(WallStruct), (GLvoid*)offsetof(WallStruct, wallNorm)); //(GLvoid*)sizeof(vec3)

		glGenBuffers(1, &vboc2);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, vboc2); //element array buffer gives the order for the vertices

		glBindVertexArray(NULL);
		glBindBuffer(GL_ARRAY_BUFFER, NULL);
	}
	else if (whichColor == 2) {
		// Load vertices into OpenGL
		glGenVertexArrays(1, &vaoc3);
		glBindVertexArray(vaoc3);

		glBindBuffer(GL_ARRAY_BUFFER, vbuf1);

		glEnableVertexAttribArray(0); //size may need to be 3 instead of 2
		glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(WallStruct), NULL);
		glEnableVertexAttribArray(1);
		glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(WallStruct), (GLvoid*)offsetof(WallStruct, wallNorm)); //(GLvoid*)sizeof(vec3)

		glGenBuffers(1, &vboc3);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, vboc3); //element array buffer gives the order for the vertices

		glBindVertexArray(NULL);
		glBindBuffer(GL_ARRAY_BUFFER, NULL);
	}
	else if (whichColor == 3) {
		// Load vertices into OpenGL
		glGenVertexArrays(1, &vaoc4);
		glBindVertexArray(vaoc4);

		glBindBuffer(GL_ARRAY_BUFFER, vbuf1);

		glEnableVertexAttribArray(0); //size may need to be 3 instead of 2
		glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(WallStruct), NULL);
		glEnableVertexAttribArray(1);
		glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(WallStruct), (GLvoid*)offsetof(WallStruct, wallNorm)); //(GLvoid*)sizeof(vec3)

		glGenBuffers(1, &vboc4);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, vboc4); //element array buffer gives the order for the vertices

		glBindVertexArray(NULL);
		glBindBuffer(GL_ARRAY_BUFFER, NULL);
	}
	

}





void WallMesh::fFloorNum(int num) // declares num floors for fSplit
{
	numFloors = num;
}



void WallMesh::ifStreamCustom(const std::vector<std::string>& text) {
	for (int i = 0; i < text.size(); i++) {
		string line = text[i];


		if (line.substr(0, 2) == "//") {
			return;//how do i actually make this good.
		}
		else if (line.find_first_of("Depth") == 0) {//set depth
			//format "Depth = 5"
			std::size_t pos = line.find("=");  //stores position of the number
			std::string numbers = line.substr(pos + 2);

			stringstream temp(numbers); //converts a string of numbers to an integer
			int x = 0;
			temp >> x;

			depth = x; //sets the depth in the GPU
		}
		else if (line.substr(0, 3) == "R =") {//rect grammar
			//format "R = rect(width,height)"
			std::string::size_type n;
			n = line.find("(");
			string f1{ line[n + 1] , line[n + 2], line[n + 3] };
			stringstream conve1(f1);
			int x = 0;
			conve1 >> x;
			dimX = x+1; //+1

			n = line.find(")");
			string f2{ line[n-3],line[n - 2], line[n - 1] };
			stringstream conve2(f2);
			int y = 0;
			conve2 >> y;
			dimY = y+1;//+1

			//colorWall = vec3(0.9f, 0.5f, 0.8f); //rgb

			wallIndices.clear(); //clears old vertice data since we used push_back method.
			wallCoordinates.clear();
			loadVertice(dimX, dimY);

		}
		else if (line.substr(0, 3) == "F -") {//Num Floors grammar
			//format "F -> F|F|F|F|F"
			std::string::size_type n;
			int count = 0;
			for (int i = 0; i < line.length(); i++) {
				// checking character in string 
				if (line[i] == 'F')
					count++;
			}
			fFloorNum(count - 1);

		}
		else if (line.substr(5, 5) == "split") {
			fSplitHasBeenCalled = TRUE;

			std::string::size_type start1;
			start1 = line.find("(");
			std::string::size_type end1;
			end1 = line.find(")");
			int diff1 = end1 - start1;
			string parenthesisData = line.substr(start1 + 1, diff1 - 1);
			//commaCount
			int commaCount = 0;
			for (int d = 0; d < parenthesisData.length(); d++) {
				if (parenthesisData[d] == ',') {
					commaCount++;
				}
				else {
				}
			}
			//name from F1 converted to 1
			string f1 = line.substr(1, 1);
			stringstream conve1(f1);
			int x = 0;
			conve1 >> x;

			splitParameter spli;
			spli.whichSplit = whichSplitMain;
			spli.splitType = parenthesisData[1];
			spli.numSplits = commaCount; //this tells us which split its on from the beginning.
			spli.split[0] = 0.1; //these are hardcoded
			spli.split[1] = 0.5;

			spli.materials[0] = "";
			spli.materials[1] = "";
			spli.materials[2] = "";
			std::string::size_type braceStart = line.find("{");
			std::string::size_type braceEnd = line.find("}");
			if (braceStart != std::string::npos && braceEnd != std::string::npos && braceEnd > braceStart) {
				std::string curlyData = line.substr(braceStart + 1, braceEnd - braceStart - 1);
				int part = 0;
				std::string::size_type pos = 0;
				while (pos <= curlyData.size() && part < 3) {
					std::string::size_type pipe = curlyData.find('|', pos);
					std::string token;
					if (pipe == std::string::npos) {
						token = curlyData.substr(pos);
						pos = curlyData.size() + 1;
					}
					else {
						token = curlyData.substr(pos, pipe - pos);
						pos = pipe + 1;
					}
					while (!token.empty() && (token.front() == ' ' || token.front() == '\t')) token.erase(0, 1);
					while (!token.empty() && (token.back() == ' ' || token.back() == '\t' || token.back() == '\r')) token.pop_back();
					spli.materials[part++] = token;
				}
			}
			fSplitParameters.push_back(spli);
			whichSplitMain++;
		}
		else if (line.substr(0, 10) == "splitFloor") {//Split grammar
			//format "splitFloor(floor,rooms)"
			//a requirement is that numFloors is known.
			std::string::size_type n;
			n = line.find("(");
			splitFloorParameter p;
			p.floorNum = line[n + 1] - '0';
			p.roomNum = line[n + 3] - '0';
			fSplitFloorParameters.push_back(p);
			fSplitFloor(p.floorNum, p.roomNum);
		}
		else {
		}
	}

	if (fSplitHasBeenCalled == TRUE) { fSplit(); }
}



static int materialSlot(const std::string& name) {
	if (name == "concrete") return 0;
	if (name == "door")     return 1;
	if (name == "glass")    return 2;
	if (name == "brick")    return 3;
	if (name == "window")   return 4;
	return -1;
}

void WallMesh::buildTexturedCells() {
	wallCoordinatesTexAll.clear();
	for (int s = 0; s < 5; s++) materialIndices[s].clear();

	for (int f = 0; f < 3; f++) {
		for (int b = 0; b < 3; b++) {
			int idx = 18 * f + 6 * b;
			int iTL = newWallIndices1[idx + 0];
			int iTR = newWallIndices1[idx + 1];
			int iBR = newWallIndices1[idx + 2];
			int iBL = newWallIndices1[idx + 4];

			int baseV = wallCoordinatesTexAll.size();
			WallStruct vTL; vTL.wallPos = wallCoordinates[iTL].wallPos; vTL.wallNorm = glm::vec2(0.0f, 0.0f);
			WallStruct vTR; vTR.wallPos = wallCoordinates[iTR].wallPos; vTR.wallNorm = glm::vec2(1.0f, 0.0f);
			WallStruct vBR; vBR.wallPos = wallCoordinates[iBR].wallPos; vBR.wallNorm = glm::vec2(1.0f, 1.0f);
			WallStruct vBL; vBL.wallPos = wallCoordinates[iBL].wallPos; vBL.wallNorm = glm::vec2(0.0f, 1.0f);
			wallCoordinatesTexAll.push_back(vTL);
			wallCoordinatesTexAll.push_back(vTR);
			wallCoordinatesTexAll.push_back(vBR);
			wallCoordinatesTexAll.push_back(vBL);

			int slot = materialSlot(fSplitParameters[1 + f].materials[b]);
			if (slot < 0) continue;

			materialIndices[slot].push_back(baseV + 0);
			materialIndices[slot].push_back(baseV + 1);
			materialIndices[slot].push_back(baseV + 2);
			materialIndices[slot].push_back(baseV + 2);
			materialIndices[slot].push_back(baseV + 3);
			materialIndices[slot].push_back(baseV + 0);
		}
	}

	if (vbufTex == 0) glGenBuffers(1, &vbufTex);
	glBindBuffer(GL_ARRAY_BUFFER, vbufTex);
	glBufferData(GL_ARRAY_BUFFER, wallCoordinatesTexAll.size() * sizeof(WallStruct), wallCoordinatesTexAll.data(), GL_STATIC_DRAW);

	for (int slot = 0; slot < 5; slot++) {
		texCount[slot] = materialIndices[slot].size();
		if (texCount[slot] == 0) continue;

		if (materialVAO[slot] == 0) glGenVertexArrays(1, &materialVAO[slot]);
		glBindVertexArray(materialVAO[slot]);
		glBindBuffer(GL_ARRAY_BUFFER, vbufTex);
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(WallStruct), NULL);
		glEnableVertexAttribArray(1);
		glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(WallStruct), (GLvoid*)offsetof(WallStruct, wallNorm));

		if (materialEBO[slot] == 0) glGenBuffers(1, &materialEBO[slot]);
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, materialEBO[slot]);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, materialIndices[slot].size() * sizeof(int), materialIndices[slot].data(), GL_STATIC_DRAW);

		glBindVertexArray(NULL);
	}
	glBindBuffer(GL_ARRAY_BUFFER, NULL);
}

void WallMesh::readingInTextures()
{
	const char * filenames[5] = {
		"Concrete-Texture1.png",
		"Door-Texture1.png",
		"Glass-Texture1.png",
		"Brick-Texture1.png",
		"Window-Texture1.png"
	};
	for (int s = 0; s < 5; s++) {
		image_data[s] = stbi_load(filenames[s], &image_width[s], &image_height[s], &num_channels[s], 0);
		glActiveTexture(GL_TEXTURE0 + s);
		prepareTexture(s);
		glBindTexture(GL_TEXTURE_2D, texture[s]);
	}
}

void WallMesh::prepareTexture(int whichTexture) {
	if (image_data[whichTexture] == NULL) return;

	GLenum format = (num_channels[whichTexture] == 4) ? GL_RGBA : GL_RGB;

	glGenTextures(1, &texture[whichTexture]);
	glBindTexture(GL_TEXTURE_2D, texture[whichTexture]);
	glTexImage2D(GL_TEXTURE_2D, 0, format, image_width[whichTexture], image_height[whichTexture], 0, format, GL_UNSIGNED_BYTE, image_data[whichTexture]);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glGenerateMipmap(GL_TEXTURE_2D);
	glBindTexture(GL_TEXTURE_2D, 0);

	stbi_image_free(image_data[whichTexture]);
	image_data[whichTexture] = NULL;
}
