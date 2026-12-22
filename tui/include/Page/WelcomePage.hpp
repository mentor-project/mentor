#pragma once

#include "Basic/AppContext.hpp"
#include <exftxui/Element/WrappedText.hpp>
#include <exftxui/Helper/KeyBoard.hpp>

namespace mentor::tui
{

constexpr static inline std::string_view logo = R"(                                                                   
                                                                   
          ____                          ___                        
        ,'  , `.                      ,--.'|_                      
     ,-+-,.' _ |              ,---,   |  | :,'    ,---.    __  ,-. 
  ,-+-. ;   , ||          ,-+-. /  |  :  : ' :   '   ,'\ ,' ,'/ /| 
 ,--.'|'   |  || ,---.   ,--.'|'   |.;__,'  /   /   /   |'  | |' | 
|   |  ,', |  |,/     \ |   |  ,"' ||  |   |   .   ; ,. :|  |   ,' 
|   | /  | |--'/    /  ||   | /  | |:__,'| :   '   | |: :'  :  /   
|   : |  | ,  .    ' / ||   | |  | |  '  : |__ '   | .; :|  | '    
|   : |  |/   '   ;   /||   | |  |/   |  | '.'||   :    |;  : |    
|   | |`-'    '   |  / ||   | |--'    ;  :    ; \   \  / |  , ;    
|   ;/        |   :    ||   |/        |  ,   /   `----'   ---'     
'---'          \   \  / '---'          ---`-'                      
                `----'                                             
                                                                   )";

inline ftxui::Element renderWelcomePage(const AppContext &) noexcept
{
    using namespace ftxui;
    using namespace exftxui;

    return vbox({
               filler(),
               hbox({
                   filler(),
                   wrappedtext(logo) | bold | color(Color::RGB(0, 240, 255)),
                   filler(),
               }),
               filler(),
           }) |
           bgcolor(Color::Black);
}

inline bool handleWelcomePageEvent(AppContext &ac, const ftxui::Event &e) noexcept
{
    if (exftxui::isKeyConfirm(e))
    {
        ac.pm.navigate(Page::select_cur_dir);
        return true;
    }
    return false;
}

} // namespace mentor::tui
