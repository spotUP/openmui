/*
    Copyright (C) 2002, The AROS Development Team. 
    All rights reserved.
    
*/

#ifndef _MUI_MENU_H
#define _MUI_MENU_H

struct NewMenu;
struct Window;
struct ZMenu;
struct NewMenu *zune_build_submenu(Object *parent);

/* obj: a shown object on the menu's screen whose render info draws the
 * skin's MUI 4 menu art; NULL draws the stock menu */
struct ZMenu *zune_open_menu(struct Window *wnd, struct NewMenu *newmenu,
    Object *obj);
struct ZMenu *zune_open_menu_at(struct Window *wnd, struct NewMenu *newmenu,
    LONG x, LONG y, Object *obj);
void zune_mouse_update(struct ZMenu *menu, int left_down);
/* returns the user data of the selected entry */
int zune_poll_menu(struct ZMenu *menu, struct MenuItem **selected);
struct MenuItem *zune_leave_menu(struct ZMenu *zmenu);
void zune_close_menu(struct ZMenu *menu);
struct Menu *zune_get_menu_pointer(struct ZMenu *menu);

#endif
