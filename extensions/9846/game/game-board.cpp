
//           Copyright Nathaniel Christen 2020.
//  Distributed under the Boost Software License, Version 1.0.
//     (See accompanying file LICENSE_1_0.txt or copy at
//           http://www.boost.org/LICENSE_1_0.txt)


#include "game-board.h"

#include "game-driver.h"
#include "game-token.h"

#include "textio.h"
USING_KANS(TextIO)

#include "in2ro-2d/mat2d.templates.h"
#include "in2ro-1d/vec1d.h"

#include "in2ro-qsvg/qsvg-web-view-dialog.h"



Game_Board::Game_Board(Game_Driver* driver)
  :  driver_(driver), //slot_positions_(16, 16, decltype(slot_positions_) ::Fixed_Preinit),
     //non_slot_positions_(15, 15, decltype(slot_positions_) ::Fixed_Preinit),
     next_token_number_(0)
{
 slot_positions_.resize(256);

#ifdef USE_NON_SLOT_POSITIONS
 for(u1 r = 1, _r = 1; r <= 16; ++r, _r += 2)
  for(u1 c = 0, _c = 1; c < 16; ++c, _c += 2)
  {
   void* pv = slot_positions_.fetch_raw(r, c);
   Game_Position* gp = new (pv) Game_Position(_r, _c);
   game_positions_by_coords_[{_r, _c}] = gp;
   game_positions_by_label_code_[gp->label_code()] = gp;
  }

 for(u1 r = 1, _r = 2; r <= 15; ++r, _r += 2)
  for(u1 c = 1, _c = 2; c <= 15; ++c, _c += 2)
  {
   void* pv = non_slot_positions_.fetch_raw(r, c);
   Game_Position* gp = new (pv) Game_Position(_r, _c);
   game_positions_by_coords_[{_r, _c}] = gp;
   game_positions_by_label_code_[gp->label_code()] = gp;
  }

 // //  init the adjacents

 for(Game_Position* gp : game_positions_by_label_code_.values())
 {
  u1 r = gp->position_row();
  u1 c = gp->position_column();

  gp->set_adjacent_positions(0, game_positions_by_coords_.value({r-1, c-1}));
  gp->set_adjacent_positions(1, game_positions_by_coords_.value({r+1, c-1}));
  gp->set_adjacent_positions(2, game_positions_by_coords_.value({r+1, c+1}));
  gp->set_adjacent_positions(3, game_positions_by_coords_.value({r-1, c+1}));
 }
#else

 for(u1 r = 0; r < 16; ++r)
  for(u1 c = 0; c < 16; ++c)
 {
  Game_Position* gp = &slot_positions_[r * 16 + c];
  gp->init(r, c);

//  qDebug() << gp->short_debug_string();

  //void* pv = slot_positions_.fetch_raw(r, c);
  //Game_Position* gp = new (pv) Game_Position(r + 1, c + 1);
  game_positions_by_coords_[{r, c}] = gp;
  game_positions_by_label_code_[gp->label_code()] = gp;
 }

#endif

}


Game_Position* Game_Board::get_game_position_by_label_code(QString lc)
{
 return game_positions_by_label_code_.value(lc);
}

Game_Position* Game_Board::get_game_position_by_coords(u1 row, u1 column)
{
 return game_positions_by_coords_.value({row, column});
}



void Game_Board::to_svg(QString in_folder, QString out_file)
{
 QDir qd(in_folder);
 QString board_start = load_file(qd.absoluteFilePath("board-start.txt"));
 QString board_end = load_file(qd.absoluteFilePath("board-end.txt"));

// QString svg_text;
 QString main_text;

 u1 slot_width = 50;

 static s1 slot_position_x_offsets[2]{1, 0};
 static s1 slot_position_y_offsets[2]{1, 0};
 s1 slot_width_offset = -1;

 static QStringList icon_kinds { "south-occupied", "north-occupied",
   "south-liberty", "north-liberty", "joint-liberty",
   "south-precursor", "north-precursor",
   "south-neutral", "north-neutral",
   "joint-neutral", "bare-neutral",
   "south-capture", "north-capture",

   "_light-hole", "_dark-hole"
  };

// QString north_copier, south_copier;
// QString icons_text;

 //   QString icons_folder = in_folder + "/stone-icons";
 //   QString text = load_file(file);
 //   QString file = icons_folder + "/" + icon;

 Game_Position* gp;

 //auto icons = [&icons_text, in_folder, &north_copier, &south_copier, this]()
 auto icon_copies = [&gp, this](QString& result)
 {
  QString xy = "x='%1' y='%2' "_qt.arg(gp->svg_x()).arg(gp->svg_y());

  for(QString icon : icon_kinds)
  {
   if(icon.startsWith("south"))
   {
    result +=
      "\n<use id='%1-%2/%3' %4 class='south-stone-icon_copied' "_qt.arg(icon).arg(gp->label_code()).arg(gp->ring_code()).arg(xy);
    result += "xlink:href='#%2_proto'/>"_qt.arg(icon);
//    driver_->register_south_stone_icon(file, icon);
//    text.replace("%ID%", "south-"_qt + icon + "_proto");
//    icons_text += "\n<!-- south " + icon + " -->\n" + text +
//      "\n <!-- end south " + icon + " -->\n";
    continue;
   }
   if(icon.startsWith("north"))
   {
    result +=
      "\n<use id='%1-%2/%3' %4 class='north-stone-icon_copied' "_qt.arg(icon).arg(gp->label_code()).arg(gp->ring_code()).arg(xy);
    result += "xlink:href='#%1_proto'/>"_qt.arg(icon);
//    driver_->register_north_stone_icon(file, icon);
//    text.replace("%ID%", "north-"_qt + icon + "_proto");
//    icons_text += "\n<!-- north " + icon + " -->\n" + text +
//      "\n <!-- end north " + icon + " -->\n";
    continue;
   }
   QString joint_class;
   if(icon.startsWith("_"))
   {
    if(!((gp->flags.is_dark_hole && icon == "_dark-hole") || (gp->flags.is_light_hole && icon == "_light-hole")))
      continue;
    joint_class = "hole";
   }
   else
     joint_class = "joint";

   result +=
     "\n<use id='%1-%2/%3' %4 class='%5-stone-icon_copied' "_qt.arg(icon).arg(gp->label_code())
       .arg(gp->ring_code()).arg(xy).arg(joint_class);
   result += "xlink:href='#%1_proto'/>"_qt.arg(icon);
  }
 };
 //icons();


 auto squares = [&main_text, &gp, icon_copies, slot_width, slot_width_offset, this]()
 {
  main_text += "\n\n<!-- squares -->\n\n";
  // //  draw squares
  static QString square_css_classes [2] {"dark-square", "light-square"};


  for(u1 r = 0; r < 16; ++r)
   for(u1 c = 0; c < 16; ++c)
   {
    u1 _r = 15 - r;
    u1 r_2 = _r / 2, c_2 = c / 2, rc_2 = (r_2 % 2) == (c_2 % 2);

    s1 slot_position_x_offset = slot_position_x_offsets[c % 2];
    s1 slot_position_y_offset = slot_position_y_offsets[r % 2];


    gp = game_positions_by_coords_[{_r, c}];

    s2 svg_x = c * slot_width + slot_position_x_offset;
    s2 svg_y = r * slot_width + slot_position_y_offset;

    gp->set_svg_x(svg_x); gp->set_svg_y(svg_y);

    QString use_text = "<!-- icons at this position -->";
    icon_copies(use_text);
    use_text += "\n  <!-- end icons at this position -->";

    QString aclass = gp->flags.is_beyond_perimeter?
      (gp->flags.is_far_corner? "far-corner" : "beyond-perimeter") :
//      gp->flags.is_dark_hole? "dark-hole" :
//      gp->flags.is_light_hole? "light-hole" :
      square_css_classes[rc_2];

//  onclick="position_clicked(event)"
    main_text += R"_(
 <a class="%1" id="%2">
  <rect x="%3" y="%4" width="%5" height="%5"/>
  %6
 </a>
 )_"_qt.arg(aclass).arg(gp->label_code())
     .arg(svg_x)
     .arg(svg_y).arg(slot_width + slot_width_offset)
     .arg(use_text);
   }
 };

 auto h_line = [&main_text](QString css_class, u2 x1, u2 x2, u2 y)
 {
  main_text += R"(
<g class='%1'>
 <line x1="%2" y1="%4" x2="%3" y2="%4"/>
</g>)"_qt.arg(css_class).arg(x1).arg(x2).arg(y);
 };

 auto v_line = [&main_text](QString css_class, u2 x, u2 y1, u2 y2)
 {
  main_text += R"(
<g class='%1'>
 <line x1="%2" y1="%3" x2="%2" y2="%4"/>
</g>)"_qt.arg(css_class).arg(x).arg(y1).arg(y2);
 };

 auto slot_borders = [&main_text, slot_width, h_line, v_line]()
 {
  // //  draw slot borders
  main_text += "\n\n<!-- slot borders -->\n\n";

  s1 draw_outer_offset = -9;
  s1 draw_inner_offset = 14;
  s2 draw_width = slot_width + draw_outer_offset;

  for(u2 r = 50; r < 850; r += 100)
  {
   for(u2 c = 50; c < 850; c += 100)
   {
    h_line("slot-border", c - draw_width, c - draw_inner_offset, r);
    h_line("slot-border", c + draw_inner_offset, c + draw_width, r);

    v_line("slot-border", c, r - draw_width, r - draw_inner_offset);
    v_line("slot-border", c, r + draw_inner_offset, r + draw_width);
   }
  }
 };

 QString more_defs;
 QString icons_folder = in_folder + "/stone-icons";

 auto icon_defs = [&more_defs, icons_folder, this]()
 {
  for(QString icon : icon_kinds)
  {
   QString file = icons_folder + "/" + icon;
   QString text = load_file(file);

   more_defs += "\n<!-- icon def: " + icon + " -->";
   text.replace("%ID%", icon + "_proto");
   more_defs += text;
   more_defs += "\n<!-- end icon def -->\n";
  }
 };

 icon_defs();


 auto polygon = [&main_text](QString element_id, QString css_class, u2 x, u2 y, QVector<QPair<s2, s2>> points)
 {
  QVector<QString> points_str(8);

  std::transform(points.begin(), points.end(), points_str.begin(), [x, y](auto pr)
  {
   return "%1,%2"_qt.arg(x + pr.first).arg(y + pr.second);
  });

  main_text += R"(
<a class="%1" id="%2"><g>
 <polygon points="%3"/>
</g></a>)"_qt.arg(css_class).arg(element_id).arg(points_str.toList().join(" "));

 };

 auto init_diamond_octagon_points_vector = [](QVector<QPair<s2, s2>>& vec, s1 ortho_x,
   s1 diag_x, s1 ortho_y = 0, s1 diag_y = 0)
 {
  if(diag_y == 0)
    diag_y = diag_x;
  if(ortho_y == 0)
    ortho_y = ortho_x;

  vec.resize(8);
  vec[0] = {0, -ortho_y};
  vec[2] = {ortho_x, 0};
  vec[4] = {0, +ortho_y};
  vec[6] = {-ortho_x, 0};
  vec[1] = {diag_x, -diag_y};
  vec[3] = {diag_x, diag_y};
  vec[5] = {-diag_x, diag_y};
  vec[7] = {-diag_x, -diag_y};
 };


 auto centers = [&main_text, this, polygon, init_diamond_octagon_points_vector]()
 {
  // //  draw centers
  main_text += "\n\n<!-- centers -->\n\n";

  static s1 visible_ortho_point = 12;
  static s1 visible_diag_point = 5;

  static s1 hidden_ortho_point = 24;
  static s1 hidden_diag_point = 20;

  static QVector<QPair<s2, s2>> visible_points;
  if(visible_points.isEmpty())
  {
   init_diamond_octagon_points_vector(visible_points, visible_ortho_point, visible_diag_point);
  }

  static QVector<QPair<s2, s2>> hidden_points;
  if(hidden_points.isEmpty())
  {
   init_diamond_octagon_points_vector(hidden_points, hidden_ortho_point, hidden_diag_point);
  }

  for(u2 r = 50, _r = 30; r < 850; r += 100, _r -= 4)
  {
   for(u2 c = 50, _c = 2; c < 850; c += 100, _c += 4)
   {
//?    Game_Position* gp = game_positions_by_coords_[{_r, _c}];

    s1 slot_position_x_offset = slot_position_x_offsets[c % 2];
    s1 slot_position_y_offset = slot_position_y_offsets[r % 2];

    s2 svg_x = c - 25; //slot_position_x_offset;
    s2 svg_y = r - 25; // + slot_position_y_offset;
   //? gp->set_svg_x(svg_x); gp->set_svg_y(svg_y);


    polygon("%1-%2_c"_qt.arg(_r).arg(_c), "visible-center-polygon", c, r, visible_points);
//?    polygon(gp->label_code(), "hidden-center-polygon", c, r, hidden_points);
   }
  }
 };

 centers();


 auto intersections = [&main_text, this, polygon, init_diamond_octagon_points_vector]()
 {
  // //  draw intersections
  main_text += "\n\n<!-- intersections -->\n\n";

  s1 base_x_offset = 0, base_y_offset = 0;
  s1 area_line_offset = -1;


  static s1 visible_ortho_point = 8;
  static s1 visible_diag_point = 4;

  static s1 hidden_ortho_point = 22;
  static s1 hidden_diag_point = 16;

  static QVector<QPair<s2, s2>> visible_points;
  if(visible_points.isEmpty())
  {
   init_diamond_octagon_points_vector(visible_points, visible_ortho_point, visible_diag_point);
  }

  static QVector<QPair<s2, s2>> hidden_points;
  if(hidden_points.isEmpty())
  {
   init_diamond_octagon_points_vector(hidden_points, hidden_ortho_point, hidden_diag_point);
  }

  for(u2 r = 100, _r = 28; r < 800; r += 100, _r -= 4)
  {
   for(u2 c = 100, _c = 4; c < 800; c += 100, _c += 4)
   {
    if(c == 400 && r == 400)
      continue;

    s1 x_offset = base_x_offset + area_line_offset*(c == 300 || c == 500),
      y_offset = base_y_offset + area_line_offset*(r == 300 || r == 500);

//    Game_Position* gp = game_positions_by_coords_[{_r, _c}];

    s2 svg_x = c - 25; //slot_position_x_offset;
    s2 svg_y = r - 25; // + slot_position_y_offset;
//    gp->set_svg_x(svg_x); gp->set_svg_y(svg_y);

    polygon("%1-%2_i"_qt.arg(_r).arg(_c), "visible-intersection-polygon", c + x_offset, r + y_offset, visible_points);
//    polygon(gp->label_code(), "hidden-intersection-polygon", c + x_offset, r + y_offset, hidden_points);
   }
  }
 };

 intersections();

#ifdef NON_SLOT_POSITIONS
 auto polygon = [&main_text](QString element_id, QString css_class, u2 x, u2 y, QVector<QPair<s2, s2>> points)
 {
  QVector<QString> points_str(8);

  std::transform(points.begin(), points.end(), points_str.begin(), [x, y](auto pr)
  {
   return "%1,%2"_qt.arg(x + pr.first).arg(y + pr.second);
  });

  main_text += R"(
<a class="%1" id="%2"><g>
 <polygon points="%3"/>
</g></a>)"_qt.arg(css_class).arg(element_id).arg(points_str.toList().join(" "));

 };

 auto init_diamond_octagon_points_vector = [](QVector<QPair<s2, s2>>& vec, s1 ortho_x,
   s1 diag_x, s1 ortho_y = 0, s1 diag_y = 0)
 {
  if(diag_y == 0)
    diag_y = diag_x;
  if(ortho_y == 0)
    ortho_y = ortho_x;

  vec.resize(8);
  vec[0] = {0, -ortho_y};
  vec[2] = {ortho_x, 0};
  vec[4] = {0, +ortho_y};
  vec[6] = {-ortho_x, 0};
  vec[1] = {diag_x, -diag_y};
  vec[3] = {diag_x, diag_y};
  vec[5] = {-diag_x, diag_y};
  vec[7] = {-diag_x, -diag_y};
 };


 auto centers = [&main_text, this, polygon, init_diamond_octagon_points_vector]()
 {
  // //  draw centers
  main_text += "\n\n<!-- centers -->\n\n";

  static s1 visible_ortho_point = 12;
  static s1 visible_diag_point = 5;

  static s1 hidden_ortho_point = 24;
  static s1 hidden_diag_point = 20;

  static QVector<QPair<s2, s2>> visible_points;
  if(visible_points.isEmpty())
  {
   init_diamond_octagon_points_vector(visible_points, visible_ortho_point, visible_diag_point);
  }

  static QVector<QPair<s2, s2>> hidden_points;
  if(hidden_points.isEmpty())
  {
   init_diamond_octagon_points_vector(hidden_points, hidden_ortho_point, hidden_diag_point);
  }

  for(u2 r = 50, _r = 30; r < 850; r += 100, _r -= 4)
  {
   for(u2 c = 50, _c = 2; c < 850; c += 100, _c += 4)
   {
    Game_Position* gp = game_positions_by_coords_[{_r, _c}];

    s1 slot_position_x_offset = slot_position_x_offsets[c % 2];
    s1 slot_position_y_offset = slot_position_y_offsets[r % 2];

    s2 svg_x = c - 25; //slot_position_x_offset;
    s2 svg_y = r - 25; // + slot_position_y_offset;
    gp->set_svg_x(svg_x); gp->set_svg_y(svg_y);


    polygon(gp->label_code() + "-v", "visible-center-polygon", c, r, visible_points);
    polygon(gp->label_code(), "hidden-center-polygon", c, r, hidden_points);
   }
  }
 };

 auto intersections = [&main_text, this, polygon, init_diamond_octagon_points_vector]()
 {
  // //  draw intersections
  main_text += "\n\n<!-- intersections -->\n\n";

  s1 base_x_offset = 0, base_y_offset = 0;
  s1 area_line_offset = -1;


  static s1 visible_ortho_point = 8;
  static s1 visible_diag_point = 4;

  static s1 hidden_ortho_point = 22;
  static s1 hidden_diag_point = 16;

  static QVector<QPair<s2, s2>> visible_points;
  if(visible_points.isEmpty())
  {
   init_diamond_octagon_points_vector(visible_points, visible_ortho_point, visible_diag_point);
  }

  static QVector<QPair<s2, s2>> hidden_points;
  if(hidden_points.isEmpty())
  {
   init_diamond_octagon_points_vector(hidden_points, hidden_ortho_point, hidden_diag_point);
  }

  for(u2 r = 100, _r = 28; r < 800; r += 100, _r -= 4)
  {
   for(u2 c = 100, _c = 4; c < 800; c += 100, _c += 4)
   {
    s1 x_offset = base_x_offset + area_line_offset*(c == 300 || c == 500),
      y_offset = base_y_offset + area_line_offset*(r == 300 || r == 500);

    Game_Position* gp = game_positions_by_coords_[{_r, _c}];

    s2 svg_x = c - 25; //slot_position_x_offset;
    s2 svg_y = r - 25; // + slot_position_y_offset;
    gp->set_svg_x(svg_x); gp->set_svg_y(svg_y);

    polygon(gp->label_code() + "-v", "visible-intersection-polygon", c + x_offset, r + y_offset, visible_points);
    polygon(gp->label_code(), "hidden-intersection-polygon", c + x_offset, r + y_offset, hidden_points);
   }
  }
 };

 auto edges = [&main_text, this, polygon, init_diamond_octagon_points_vector]()
 {
  // //  draw edges
  main_text += "\n\n<!-- edges -->\n\n";

  s1 base_x_offset = 0, base_y_offset = 0;
  s1 area_line_offset = -1;


  static s1 visible_ortho_point_y = 1;
  static s1 visible_ortho_point_x = 13;
  static s1 visible_diag_point_x = 15;
  static s1 visible_diag_point_y = 2;

  static s1 hidden_ortho_point_y = 10;
  static s1 hidden_ortho_point_x = 23;
  static s1 hidden_diag_point_x = 25;
  static s1 hidden_diag_point_y = 8;


  static QVector<QPair<s2, s2>> visible_points;
  if(visible_points.isEmpty())
  {
   init_diamond_octagon_points_vector(visible_points, visible_ortho_point_x,
     visible_diag_point_x, visible_ortho_point_y, visible_diag_point_y);
  }

  static QVector<QPair<s2, s2>> hidden_points;
  if(hidden_points.isEmpty())
  {
   init_diamond_octagon_points_vector(hidden_points, hidden_ortho_point_x,
     hidden_diag_point_x, hidden_ortho_point_y,
     hidden_diag_point_y);
  }

  for(u2 r = 100, _r = 28; r < 800; r += 100, _r -= 4)
  {
   for(u2 c = 50, _c = 2; c < 850; c += 100, _c += 4)
   {
    s1 x_offset = base_x_offset,
      y_offset = base_y_offset + area_line_offset*(r == 300 || r == 500);

    Game_Position* gp = game_positions_by_coords_[{_r, _c}];
    s2 svg_x = c - 25; //slot_position_x_offset;
    s2 svg_y = r - 25; // + slot_position_y_offset;
    gp->set_svg_x(svg_x); gp->set_svg_y(svg_y);


    polygon(gp->label_code() + "-v", "visible-edge-polygon", c + x_offset, r + y_offset, visible_points);
    polygon(gp->label_code(), "hidden-edge-polygon", c + x_offset, r + y_offset, hidden_points);
   }
  }
 };


 auto sides = [&main_text, this, polygon,
   init_diamond_octagon_points_vector]()
 {
  // //  draw sides
  main_text += "\n\n<!-- sides -->\n\n";

  s1 base_x_offset = 0, base_y_offset = 0;
  s1 area_line_offset = -1;

  static s1 visible_ortho_point_y = 13;
  static s1 visible_ortho_point_x = 1;
  static s1 visible_diag_point_x = 2;
  static s1 visible_diag_point_y = 15;

  static s1 hidden_ortho_point_y = 23;
  static s1 hidden_ortho_point_x = 10;
  static s1 hidden_diag_point_x = 8;
  static s1 hidden_diag_point_y = 25;


  static QVector<QPair<s2, s2>> visible_points;
  if(visible_points.isEmpty())
  {
   init_diamond_octagon_points_vector(visible_points, visible_ortho_point_x,
     visible_diag_point_x, visible_ortho_point_y, visible_diag_point_y);
  }

  static QVector<QPair<s2, s2>> hidden_points;
  if(hidden_points.isEmpty())
  {
   init_diamond_octagon_points_vector(hidden_points, hidden_ortho_point_x,
     hidden_diag_point_x, hidden_ortho_point_y,
     hidden_diag_point_y);
  }

  for(u2 r = 50, _r = 30; r < 850; r += 100, _r -= 4)
  {
   for(u2 c = 100, _c = 4; c < 800; c += 100, _c += 4)
   {
    s1 x_offset = base_x_offset + area_line_offset*(c == 300 || c == 500),
      y_offset = base_y_offset;

    Game_Position* gp = game_positions_by_coords_[{_r, _c}];
    s2 svg_x = c - 25; //slot_position_x_offset;
    s2 svg_y = r - 25; // + slot_position_y_offset;
    gp->set_svg_x(svg_x); gp->set_svg_y(svg_y);


    polygon(gp->label_code() + "-v", "visible-side-polygon", c + x_offset, r + y_offset, visible_points);
    polygon(gp->label_code(), "hidden-side-polygon", c + x_offset, r + y_offset, hidden_points);
   }
  }
 };
#endif


 u2 board_left_offset = 0;
 u2 total_board_width = 800;

 u2 board_top_offset = 0;
 u2 total_board_height = 800;

 auto gridlines = [&main_text, total_board_width, board_left_offset,
   total_board_height, board_top_offset,
   h_line, v_line]()
 {
  main_text += "\n\n<!-- gridlines -->\n\n";
  // //  draw gridlines
  static QString gridline_css_classes [4] {"", "gridline", "area-gridline", "center-gridline"};

  for(u2 r = 100; r < 800; r += 100)
  {
   s1 offset = //(r == 400)? 3 :
                           1 + ((r == 300) | (r == 500));

//   //Game_Position* gp = game_positions_by_coords_[{_r, _c}];
//    main_text += R"(
//  <g class='%1'>
//   <line x1="0" y1="%2" x2="800" y2="%2"/>
//  </g>)"_qt.arg(gridline_css_classes[offset]).arg(r - offset);

   h_line(gridline_css_classes[offset], board_left_offset,
     board_left_offset + total_board_width, r - offset + 1);

  }

  for(u2 c = 100; c < 800; c += 100)
  {
   s1 offset = //(c == 400)? 3 :
                           1 + (c == 300 | c == 500);


//    //Game_Position* gp = game_positions_by_coords_[{_r, _c}];
//    main_text += R"(
//  <g class='%1'>
//   <line x1="%2" y1="0" x2="%2" y2="800"/>
//  </g>)"_qt.arg(gridline_css_classes[offset]).arg(c - offset);

    v_line(gridline_css_classes[offset], c - offset + 1,
      board_top_offset, board_top_offset + total_board_height);

  }

  u1 mid_width = 20;
  u1 mid_height = 20;

  h_line(gridline_css_classes[3], board_left_offset + total_board_width / 2 - mid_width,
    board_left_offset + total_board_width / 2 + mid_width, 400);

  v_line(gridline_css_classes[3], 400, board_top_offset + total_board_height / 2 - mid_height,
    board_top_offset + total_board_height / 2 + mid_height);


  u1 edge_width = 40;
  u1 edge_height = 40;
  u1 edge_hoffset = 20;
  u1 edge_voffset = 20;

  h_line(gridline_css_classes[3], board_left_offset + edge_hoffset,
    board_left_offset + edge_hoffset + edge_width, 400);

  h_line(gridline_css_classes[3], board_left_offset + total_board_width - edge_width - edge_hoffset,
    board_left_offset + total_board_width - edge_hoffset, 400);

  v_line(gridline_css_classes[3], 400, board_top_offset + edge_voffset,
    board_top_offset + edge_height + edge_voffset);

  v_line(gridline_css_classes[3], 400, board_top_offset + total_board_height - edge_height - edge_voffset,
    board_top_offset + total_board_height - edge_voffset);

 };
  // for(u1 r = 1, _r = 1; r <= 16; ++r, _r += 2)
  //  for(u1 c = 0, _c = 1; c < 16; ++c, _c += 2)
  //  {
  //   Game_Position* gp = game_positions_by_coords_[{_r, _c}];

  //  }

 gridlines(); squares(); slot_borders(); //centers(); intersections(); edges(); sides();

 board_start.replace("%MORE-DEFS%", more_defs);

 board_end.replace("%TOKENS%", "");
 board_end.replace("%TEXT-INDICATORS%", "");
 board_end.replace("%MOVE-INDICATORS%", "");


 QString svg_text = board_start + main_text + board_end;

 save_file(out_file, svg_text);

 return;

#ifdef HIDE
 QString north_copier, south_copier;

 QString icons_text;
 auto icons = [&icons_text, in_folder, &north_copier, &south_copier, this]()
 {

  QString icons_folder = in_folder + "/stone-icons";

  for(QString icon : icon_kinds)
  {
   QString file = icons_folder + "/" + icon;
   QString text = load_file(file);

   if(icon.startsWith("south"))
   {
    south_copier +=
      "\n<use id='%1' class='south-stone-icon_copied' "_qt.arg(icon);
    south_copier += "xlink:href='#south-%2_proto'/>"_qt.arg(icon);
    driver_->register_south_stone_icon(file, icon);
    text.replace("%ID%", "south-"_qt + icon + "_proto");
    icons_text += "\n<!-- south " + icon + " -->\n" + text +
      "\n <!-- end south " + icon + " -->\n";
   }
   else if(icon.startsWith("north"))
   {
    north_copier +=
      "\n<use id='%1' class='south-stone-icon_copied' "_qt.arg(icon);
    north_copier += "xlink:href='#south-%2_proto'/>"_qt.arg(icon);
    driver_->register_north_stone_icon(file, icon);
    text.replace("%ID%", "north-"_qt + icon + "_proto");
    icons_text += "\n<!-- north " + icon + " -->\n" + text +
      "\n <!-- end north " + icon + " -->\n";
   }
  }
 };
 icons();


 driver_->register_new_token(1, "token-s0");
 driver_->register_new_token(2, "token-n0");
#endif

 QString north_copier, south_copier;

 QString tokens_text;
 auto tokens = [&tokens_text, in_folder, north_copier, south_copier, this]()
 {
  for(u1 i = 1; i <= 30; ++i)
  {
   QString s_id = "token-s"_qt + QString::number(i);
   QString n_id = "token-n"_qt + QString::number(i);

   driver_->register_new_token(1, s_id);
   driver_->register_new_token(2, n_id);

   s1 g_translate_x = -15, g_translate_y = -15;
   r4 scale_x = .6, scale_y = .6;

   tokens_text += R"_(
<a class='south-token_base south-token_in-play' id='%1'>
 <circle cx='0' cy='0' r='13' />
  <g transform="translate(%5, %6) scale(%7, %8)">
  <!-- stone icon representations -->
  %2
  <!-- end stone icon representations -->
  </g>
</a>

<a class='north-token_base north-token_in-play' id='%3'>
 <circle cx='0' cy='0' r='13' />
  <g transform="translate(%5, %6) scale(%7, %8)">
  <!-- stone icon representations -->
  %4
  <!-- end stone icon representations -->
  </g>
</a>
)_"_qt.arg(s_id).arg(south_copier.arg(i))
      .arg(n_id).arg(north_copier.arg(i))
      .arg(g_translate_x).arg(g_translate_y)
      .arg(scale_x).arg(scale_y);
  }
 };
 tokens();

 QString move_indicators_text;
 auto move_indicators = [&move_indicators_text, this]()
 {
  // // is 60 enough?
  for(u1 i = 1; i <= 60; ++i)
  {
   QString id = "mi"_qt + QString::number(i);
   driver_->register_move_indicator(id);

   move_indicators_text += R"_(
<a class='move-indicator' id='%1'>
 <circle cx='0' cy='0' r='12' /></a>)_"_qt.arg(id);
  }

  for(u1 i = 1; i <= 8; ++i)
  {
   QString id = "cmi"_qt + QString::number(i);
   driver_->register_capture_move_indicator(id);

   move_indicators_text += R"_(
<a class='capture-move-indicator' id='%1'>
 <circle cx='0' cy='0' r='12' /></a>)_"_qt.arg(id);
  }
 };
 move_indicators();


 QString text_indicators_text;
 auto text_indicators = [&text_indicators_text]()
 {
  for(u1 i = 1; i <= 30; ++i)
  {
   QString s_id = "txt-s"_qt + QString::number(i);
   QString n_id = "txt-n"_qt + QString::number(i);
   text_indicators_text += R"_(
<g class="hidden-text-indicator" id="txt-s%1">
 <text class="text-indicator" x="%2" y="5">%1</text>
</g>
<g class="hidden-text-indicator" id="txt-n%1">
 <text class="text-indicator" x="%2" y="5">%1</text>
</g>
                           )_"_qt.arg(i).arg(i < 10? -4 : -7);
  }
 };
 text_indicators();

 board_end.replace("%TOKENS%", tokens_text);

 //?board_end.replace("%ICONS%", icons_text);

 board_end.replace("%TEXT-INDICATORS%", text_indicators_text);

 board_end.replace("%MOVE-INDICATORS%", move_indicators_text);

// QString svg_text = board_start + main_text + board_end;

// save_file(out_file, svg_text);

}


void Game_Board::debug_board(QString file)
{
 QString summary;

 for(auto [key, gp] : game_positions_by_label_code_.toStdMap())
 //for(Game_Position* gp : game_positions_by_label_code_.values())
 {
  if(key != gp->label_code())
    qDebug() << "Unexpected problem in label code";
  summary += "\n==== "_qt + gp->label_code() + "\n" + gp->summary() + "-----\n";
 }

 save_file(file, summary);

}

Game_Position* Game_Board::get_game_position_by_path_code(Game_Position* start_position, u1 direction)
{
 // //  path codes:
  //    6 5 4
  //    7   3
  //    8 1 2

 switch(direction)
 {
 case 1:
  return get_game_position_by_coords(start_position->position_row() - 2,
    start_position->position_column());

 case 2:
  return get_game_position_by_coords(start_position->position_row() - 2,
    start_position->position_column() + 2);

 case 3:
  return get_game_position_by_coords(start_position->position_row(),
    start_position->position_column() + 2);

 case 4:
  return get_game_position_by_coords(start_position->position_row() + 2,
    start_position->position_column() + 2);

 case 5:
  return get_game_position_by_coords(start_position->position_row() + 2,
    start_position->position_column());

 case 6:
  return get_game_position_by_coords(start_position->position_row() + 2,
    start_position->position_column() - 2);

 case 7:
  return get_game_position_by_coords(start_position->position_row(),
    start_position->position_column() - 2);

 case 8:
  return get_game_position_by_coords(start_position->position_row() - 2,
    start_position->position_column() - 2);

 default: return nullptr;
 }
}


