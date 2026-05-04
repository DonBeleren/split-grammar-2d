#ifndef WALLMESH_HPP
#define WALLMESH_HPP

#include <string>
#include <vector>
#include <utility>
#include <glm/glm.hpp>
#include "gl_core_3_3.h"

class WallMesh {
public:
	WallMesh();
	~WallMesh();

	// Return the bounding box of this object
	std::pair<glm::vec3, glm::vec3> boundingBox() const
	{
		return std::make_pair(minBB1, maxBB1);
	}


	//constructor
	glm::vec3 colorWall;
	glm::vec3 colorOutline;


	//functions
	void loadVertice(int width, int height);
		struct wallCoordinates {   
					int width;
					int height;
				};
		// Mesh vertex format
		struct WallStruct {
			glm::vec2 wallPos;		// Position
			glm::vec2 wallNorm;		// Normal
		};
		struct WallStruct w;
		GLuint vao1;		// Vertex array object

		int indice;
		std::vector<WallStruct> wallCoordinates;
		std::vector<int> wallIndices;

		float step;

	void readWallTxt(const std::vector<std::string>& text);

	void ifStreamCustom(const std::vector<std::string>& text);
		int depth = -50;;              //Depth Grammar
       
		//Rect Grammar

		std::vector<int> numOfFloors;  //F -> F|F|F|F|F  Grammar
		
		
		struct splitParameter {        //split Grammar
			int whichSplit; //starts 0 and counts from the first split to last split
			char splitType; //either x or y
			int numSplits; // number of splits for that split time
			float split[2];
			std::string materials[3]; //material name per cell from { ... }
		};
		std::vector<splitParameter> fSplitParameters;
		//int splitNum;
		int whichSplitMain = 0;


		struct splitFloorParameter {   //splitFLoor Grammar
			int floorNum;
			int roomNum;
		};
		
		std::vector<splitFloorParameter> fSplitFloorParameters;
		int dimX;
		int dimY;

	void fFloorNum(int num);
		int numFloors;

	void fSplit();
		bool fSplitOutlineHasBeenCalled = FALSE;
		bool fSplitHasBeenCalled = FALSE;
		bool fSplitFloorHasBeenCalled = FALSE;
		float split;
		float verticeOffsetX = 0;
		float verticeOffsetY = 0;
		float floorOffset = 0;
		float columnOffset = 0;
		float roomOffset = 0;

		std::vector<int> newWallIndices0;
		std::vector<int> newWallIndices1;

		std::vector<int> newWallIndicesColor1;
		std::vector<int> newWallIndicesColor2;
		std::vector<int> newWallIndicesColor3;

		//also in splitFloor
		int verticePerRow;
		int verticePerColumn;
		int verticePerRoomX[10][5] = { 0 }; // [layer][split]
		int verticePerRoomY[10][5] = { 0 };
		/*float verticePerRoomYL1;
		float verticePerRoomXL2;
		float verticePerRoomYL2;*/
		int totalRooms = 0;
		
	void fSplitFloor(int floor, int rooms);//split function

		float verticePerRoomX_Floor;
		float verticePerRoomY_Floor;
		int currentFloor = 0;//floor is from 1 to numFloors
		int currentRooms = 0;
		float verticePerFloor;
		std::vector<int> newWallIndices;

	void roomOutline();
		std::vector<int> roomOutlineIndice;
		GLuint rvao = 0;
		GLuint rvbo = 0;

	void WallMesh::makeVertexArrayColors(int whichColor);
		GLuint vaoc1 = 0;
		GLuint vboc1 = 0;

		GLuint vaoc2 = 0;
		GLuint vboc2 = 0;

		GLuint vaoc3 = 0;
		GLuint vboc3 = 0;

		GLuint vaoc4 = 0;
		GLuint vboc4 = 0;


	void readingInTextures();
		//textures
		GLuint texture[5] = { 0, 0, 0, 0, 0 };
		int image_width[5] = { 0 };
		int image_height[5] = { 0 };
		int num_channels[5] = { 0 };
		unsigned char * image_data[5] = { NULL };
		//end textures

	void prepareTexture(int whichTexture);

	void buildTexturedCells();
		GLuint vbufTex = 0;
		std::vector<WallStruct> wallCoordinatesTexAll;
		std::vector<int> materialIndices[5];
		GLuint materialVAO[5] = { 0, 0, 0, 0, 0 };
		GLuint materialEBO[5] = { 0, 0, 0, 0, 0 };
		int texCount[5] = { 0, 0, 0, 0, 0 };
		
	
	
protected:
	void release();		//Release OpenGL resources

	// Bounding box
	glm::vec3 minBB1;
	glm::vec3 maxBB1;

	// OpenGL resources
	
	GLuint vbuf1;	    // Vertex buffer
	GLsizei wArraySize;	// Number of vertices
	GLuint ebo1;

	//GLsizei vcount1;	// Number of vertices
	void WallMesh::makeVertexArrayObj();
	void WallMesh::makeVertexArrayContour();


private:
	// Disallow copy and move
	WallMesh(const WallMesh& other);
	WallMesh(WallMesh&& other);
	WallMesh& operator=(const WallMesh& other);
	WallMesh& operator=(WallMesh&& other);
	
};

#endif