#include "MainWindow.h"


MainWindow::MainWindow(QWidget *parent, Qt::WindowFlags flags)
	: QMainWindow(parent, flags)
{
	ui.setupUi(this);

	connect(ui.actionExit, SIGNAL(triggered()), this, SLOT(close()));
	connect(ui.actionRead_Txt, SIGNAL(triggered()), this, SLOT(onReadTxt()));

	// Specify OpenGL context settings
	QGLFormat fmt;
	fmt.setVersion(3, 3);
	fmt.setProfile(QGLFormat::CoreProfile);

	// setup the OpenGL widget
	glWidget = new GLWidget3D(fmt);
	setCentralWidget(glWidget);
}

void MainWindow::onReadTxt()
{
	glWidget->readTxt("Facade.txt");
}

void MainWindow::keyReleaseEvent(QKeyEvent* e) {
	switch (e->key()) {
	case Qt::Key_Escape:
		QApplication::quit();
		break;
	default:
		QMainWindow::keyReleaseEvent(e);
		break;
	}
}
