
//           Copyright Nathaniel Christen 2020.
//  Distributed under the Boost Software License, Version 1.0.
//     (See accompanying file LICENSE_1_0.txt or copy at
//           http://www.boost.org/LICENSE_1_0.txt)


#include "main-game-variant.h"

#include "9846/game/game-position.h""

#include "9846/game/game-driver.h"

#include <QDebug>


Main_Game_Variant::Main_Game_Variant(QString name, Game_Driver* parent_driver)
  :  Game_Variant(name, parent_driver)
{

}


void Main_Game_Variant::run_South_turn_1()
{
 parent_driver_->workbench_rows(workbench_, 1, 5);

 for(Game_Position* gp : workbench_)
 {
  gp->temp_flag(Game_Position::Temporary_Flags::Clear)
    .temp_flag(Game_Position::Temporary_Flags::South_Liberty);
 }

 qDebug() << "w";

}




void Main_Game_Variant::check_move_options(Game_Token* token,
  Game_Position* start_position, Move_Option_Vector& move_options)
{
 Game_Token::Token_Kind kind = get_underlying_token_kind(token);
 switch(kind)
 {
 case Game_Token::Token_Kind::Singleton:
  {
   switch(start_position->position_kind())
   {
   case Game_Position::Position_Kind::Center:
//?     check_move_options_Bishop(token, start_position, move_options); break;
   case Game_Position::Position_Kind::Intersection:
//?     check_move_options_Knight(token, start_position, move_options); break;
     //qDebug() << "knight"; break;
   case Game_Position::Position_Kind::Edge:
   case Game_Position::Position_Kind::Side:
//?     check_move_options_Rook(token, start_position, move_options); break;
   case Game_Position::Position_Kind::Slot:
//?     check_move_options_JQK(token, start_position, move_options); break;


    // qDebug() << "pawn"; break;
   default: break;
   }
   break;
  }
  break;

 case Game_Token::Token_Kind::Ace:
   qDebug() << "ace"; break;

 case Game_Token::Token_Kind::Queen:
   qDebug() << "queen"; break;

 case Game_Token::Token_Kind::Jack:
   qDebug() << "jack"; break;

 case Game_Token::Token_Kind::King:
   qDebug() << "king"; break;

 default: break;

 }



}






