#include<sstream>

#include <console/TConsole.h>

#include <core/Debug.h>

#include <gui/base/TUI_ParentLess.h>

#include <gui/base/TUI_SimpleFrame.h>


#include <gui/base/TUI_Frame.h>
#include <gui/elements/TUI_Label.h>
#include <gui/elements/TUI_Bitmap.h>

#include <gui/elements/TUI_Scrollbar.h>
#include <gui/elements/TUI_Scrollwheel.h>
#include <gui/elements/TUI_ScrollFrame.h>
#include <gui/elements/TUI_Button.h>
#include <gui/elements/TUI_BitmapButton.h>
#include <gui/elements/TUI_Menu.h>
#include <gui/elements/TUI_ContextButton.h>

#include <gui/elements/TUI_Edit.h>
#include <gui/elements/TUI_Memo.h>

#include <gui/windows/TUI_FPSMark.h>

#include <gui/elements/TUI_MenuButton.h>

#include <gui/elements/TUI_MenuPanel.h>

#include <gui/elements/TUI_Slider.h>
#include <gui/elements/TUI_ValueBox.h>
#include <gui/elements/TUI_ParameterBox.h>

#include <gui/windows/TWF_Window.h>

//############################# INCLUDING ENTITIES ############################
#include <world/entities/TBaseSingleCell.h>



#include <nnet/Neurons.h>
#include <nnet/NNetwork.h>
#include <gui/windows/TWF_NRender.h>

#include <world/entities/TFood.h>
#include <world/entities/TSeed.h>
#include <world/entities/TRock.h>
#include <world/entities/TPoison.h>

#include <world/entities/TBot.h>

#include <core/Instancing.h>
#include <world/entities/TSpawner.h>
#include <core/Instancing.cpp>

#include <gui/windows/paint/TWF_PaintMenu.h>
#include <gui/windows/TWF_GraphView.h>
#include <gui/windows/TWF_Console.h>
#include <gui/windows/TWF_Properties.h>

