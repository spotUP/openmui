/*
    Copyright (C) 1995-2019, The AROS Development Team. All rights reserved.
*/

#define MUIMASTER_YES_INLINE_STDARG

#include <exec/types.h>
#include <utility/date.h>

#include <aros/debug.h>
#include <aros/asmcall.h>

#include <proto/alib.h>
#include <proto/muimaster.h>
#include <proto/graphics.h>
#include <proto/intuition.h>
#include <proto/utility.h>
#include <proto/timer.h>

#include <string.h>
#include <stdio.h>

#include "clock.h"
#include "clock_private.h"

#define SHADOW_OFFX 4
#define SHADOW_OFFY 4


/*** Methods ****************************************************************/
IPTR Clock__OM_NEW(Class *cl, Object *obj, struct opSet *msg)
{
    struct Clock_DATA *data;
    struct TagItem      *ti;
    
    obj = (Object *) DoSuperNewTags
    (
        cl, obj, NULL,
    
        MUIA_InnerLeft,   4,
        MUIA_InnerTop,    4,
        MUIA_InnerRight,  4,
        MUIA_InnerBottom, 4,
        
        TAG_MORE, (IPTR) msg->ops_AttrList
    );
        
    if (!obj) return 0;
    
    data = INST_DATA(cl, obj);
    data->frozen = GetTagData(MUIA_Clock_Frozen, FALSE, msg->ops_AttrList) ? TRUE : FALSE;
    data->edithand = (WORD)GetTagData(MUIA_Clock_EditHand, (IPTR)-1, msg->ops_AttrList);
    data->editpen = -1;
    
    if ((ti = FindTagItem(MUIA_Clock_Time, msg->ops_AttrList)))
    {
        struct ClockData *cd = (struct ClockData *)ti->ti_Data;
        
        data->clockdata = *cd;
    }
    else
    {
        struct timeval tv;
        
        GetSysTime(&tv);
        Amiga2Date(tv.tv_secs, &data->clockdata);
    }
    
    data->ihn.ihn_Flags  = MUIIHNF_TIMER;
    data->ihn.ihn_Method = MUIM_Clock_Timer;
    data->ihn.ihn_Object = obj;
    data->ihn.ihn_Millis = 1000;
    
    return (IPTR)obj;
}


IPTR Clock__OM_DISPOSE(Class *cl, Object *obj, Msg msg)
{
    return DoSuperMethodA(cl, obj, msg);
}


IPTR Clock__OM_SET(Class *cl, Object *obj, struct opSet *msg)
{
    struct Clock_DATA *data = INST_DATA(cl, obj);
    struct TagItem       *tags  = msg->ops_AttrList;
    struct TagItem       *tag;
    BOOL                  redraw = FALSE;
    
    while ((tag = NextTagItem(&tags)) != NULL)
    {
        switch(tag->ti_Tag)
        {
            case MUIA_Clock_Time:
                data->clockdata = *(struct ClockData *)tag->ti_Data;
                redraw = TRUE;
                break;

            case MUIA_Clock_Hour:
                data->clockdata.hour = tag->ti_Data;
                redraw = TRUE;
                break;

            case MUIA_Clock_Min:
                data->clockdata.min = tag->ti_Data;
                redraw = TRUE;
                break;

            case MUIA_Clock_Sec:
                data->clockdata.sec = tag->ti_Data;
                redraw = TRUE;
                break;

            case MUIA_Clock_Frozen:
                data->frozen = tag->ti_Data ? TRUE : FALSE;
                break;
                
            case MUIA_Clock_EditHand:
                data->edithand = tag->ti_Data;
                redraw = TRUE;
                break;
                
        } /* switch(tag->ti_Tag) */
        
    } /* while ((tag = NextTagItem(&tags)) != NULL) */
    
    if (redraw)
    {
         MUI_Redraw(obj, MADF_DRAWUPDATE);
    }
    
    return DoSuperMethodA(cl, obj, (Msg)msg);
}


IPTR Clock__OM_GET(Class *cl, Object *obj, struct opGet *msg)
{
    struct Clock_DATA *data = INST_DATA(cl, obj);
    IPTR              retval = TRUE;
    
    switch(msg->opg_AttrID)
    {
        case MUIA_Clock_Time:
            *(struct ClockData **)msg->opg_Storage = &data->clockdata;
            break;

        case MUIA_Clock_Hour:
            *msg->opg_Storage = data->clockdata.hour;
            break;

        case MUIA_Clock_Min:
            *msg->opg_Storage = data->clockdata.min;
            break;
            
        case MUIA_Clock_Sec:
            *msg->opg_Storage = data->clockdata.sec;
            break;

        case MUIA_Clock_Frozen:
            *msg->opg_Storage = data->frozen;
            break;
            
        case MUIA_Clock_EditHand:
            *msg->opg_Storage = data->edithand;
            break;
            
        default:
            retval = DoSuperMethodA(cl, obj, (Msg)msg);
            break;
    }
    
    return retval;
}


IPTR Clock__MUIM_Setup(Class *cl, Object *obj, struct MUIP_Setup *msg)
{
    struct Clock_DATA *data = INST_DATA(cl, obj);
    
    if (!DoSuperMethodA(cl, obj, (Msg)msg)) return FALSE;

    DoMethod(_app(obj), MUIM_Application_AddInputHandler, (IPTR) &data->ihn);

    return TRUE;
}

IPTR Clock__MUIM_Show(Class *cl, Object *obj, struct MUIP_Setup *msg)
{
    struct Clock_DATA *data = INST_DATA(cl, obj);
    
    if (!DoSuperMethodA(cl, obj, (Msg)msg)) return FALSE;

    data->editpen = ObtainBestPen(_screen(obj)->ViewPort.ColorMap,
                                  0xFFFFFFFF,
                                  0xD8D8D8D8,
                                  0x00000000,
                                  OBP_Precision, PRECISION_GUI,
                                  OBP_FailIfBad, FALSE,
                                  TAG_DONE);
    return TRUE;
}

IPTR Clock__MUIM_Hide(Class *cl, Object *obj, struct MUIP_Cleanup *msg)
{
    struct Clock_DATA *data = INST_DATA(cl, obj);
 
    if (data->editpen != -1)
    {
        ReleasePen(_screen(obj)->ViewPort.ColorMap, data->editpen);
        data->editpen = -1;
    }
    
    return DoSuperMethodA(cl, obj, (Msg)msg);
}


IPTR Clock__MUIM_Cleanup(Class *cl, Object *obj, struct MUIP_Cleanup *msg)
{
    struct Clock_DATA *data = INST_DATA(cl, obj);
 
    if (data->clockbm)
    {
        WaitBlit();
        FreeBitMap(data->clockbm);
        FreeRaster(data->clockraster, data->clockbmw, data->clockbmh);
        data->clockbm = NULL;
        data->clockraster = NULL;
    }
    DoMethod(_app(obj), MUIM_Application_RemInputHandler, (IPTR) &data->ihn);
    
    return DoSuperMethodA(cl, obj, (Msg)msg);
}


IPTR Clock__MUIM_AskMinMax(Class *cl, Object *obj, struct MUIP_AskMinMax *msg)
{
    DoSuperMethodA(cl, obj, (Msg)msg);
    
    msg->MinMaxInfo->MinWidth  += 31;
    msg->MinMaxInfo->MinHeight += 31;
    msg->MinMaxInfo->DefWidth  += 31;
    msg->MinMaxInfo->DefHeight += 31;
    msg->MinMaxInfo->MaxWidth   = MUI_MAXMAX;
    msg->MinMaxInfo->MaxHeight  = MUI_MAXMAX;

    return TRUE;
}


/* Angles in half degrees (720 to the turn, counter-clockwise from three
 * o'clock): sin(0..90 degrees) * 32768. The clock is drawn once a second: 130
 * sin() and cos() calls of the floating point maths libraries each time took
 * a good part of a 68000. */
#define TURN 720
static const UWORD sine[TURN / 4 + 1] =
{
    0, 286, 572, 858, 1144, 1429, 1715, 2000, 2286, 2571,
    2856, 3141, 3425, 3709, 3993, 4277, 4560, 4843, 5126, 5408,
    5690, 5971, 6252, 6533, 6813, 7092, 7371, 7650, 7927, 8204,
    8481, 8757, 9032, 9307, 9580, 9854, 10126, 10397, 10668, 10938,
    11207, 11476, 11743, 12010, 12275, 12540, 12803, 13066, 13328, 13589,
    13848, 14107, 14365, 14621, 14876, 15131, 15384, 15636, 15886, 16136,
    16384, 16631, 16877, 17121, 17364, 17606, 17847, 18086, 18324, 18560,
    18795, 19028, 19261, 19491, 19720, 19948, 20174, 20399, 20622, 20843,
    21063, 21281, 21498, 21713, 21926, 22138, 22348, 22556, 22763, 22967,
    23170, 23372, 23571, 23769, 23965, 24159, 24351, 24542, 24730, 24917,
    25102, 25285, 25466, 25645, 25822, 25997, 26170, 26341, 26510, 26677,
    26842, 27005, 27166, 27325, 27482, 27636, 27789, 27939, 28088, 28234,
    28378, 28520, 28660, 28797, 28932, 29066, 29197, 29325, 29452, 29576,
    29698, 29818, 29935, 30050, 30163, 30274, 30382, 30488, 30592, 30693,
    30792, 30888, 30983, 31075, 31164, 31251, 31336, 31419, 31499, 31576,
    31651, 31724, 31795, 31863, 31928, 31991, 32052, 32110, 32166, 32219,
    32270, 32319, 32365, 32408, 32449, 32488, 32524, 32557, 32588, 32617,
    32643, 32667, 32688, 32707, 32723, 32737, 32748, 32757, 32763, 32767,
    32768
};

/* sin(angle) * radius, cut towards 0; angle 0 or more */
static WORD sin_r(WORD angle, WORD radius)
{
    WORD v;
    BOOL neg;

    while (angle >= TURN)
        angle -= TURN;
    if ((neg = angle >= TURN / 2))
        angle -= TURN / 2;
    if (angle > TURN / 4)
        angle = TURN / 2 - angle;
    v = ((ULONG)sine[angle] * (UWORD)radius) >> 15;
    return neg ? -v : v;
}

static WORD cos_r(WORD angle, WORD radius)
{
    return sin_r(angle + TURN / 4, radius);
}

static void DrawHand
(
    struct RastPort *rp, WORD cx, WORD cy, WORD angle,
    WORD radius1, WORD radius2
)
{
    WORD x, y;
    
    x = cx + cos_r(angle + TURN / 2, radius1);
    y = cy - sin_r(angle + TURN / 2, radius1);
    
    AreaMove(rp, x, y);

    x = cx + cos_r(angle + TURN / 4, radius1);
    y = cy - sin_r(angle + TURN / 4, radius1);
    
    AreaDraw(rp, x, y);
    
    x = cx + cos_r(angle, radius2);
    y = cy - sin_r(angle, radius2);
    
    AreaDraw(rp, x, y);
    
    x = cx + cos_r(angle + TURN / 4 * 3, radius1);
    y = cy - sin_r(angle + TURN / 4 * 3, radius1);
     
    AreaDraw(rp, x, y);
    
    x = cx + cos_r(angle + TURN / 2, radius1);
    y = cy - sin_r(angle + TURN / 2, radius1);
    
    AreaDraw(rp, x, y);
    
    AreaEnd(rp);
}


static void DrawThinHand(struct RastPort *rp, WORD cx, WORD cy, WORD angle, WORD radius)
{
    WORD x, y;
    
    Move(rp, cx, cy);
    
    x = cx + cos_r(angle, radius);
    y = cy - sin_r(angle, radius);
    
    Draw(rp, x, y);
}

IPTR Clock__MUIM_Draw(Class *cl, Object *obj, struct MUIP_Draw *msg)
{
    struct Clock_DATA *data = INST_DATA(cl, obj);
    struct RastPort      *obj_rp;
    struct Region        *region;
    struct Rectangle     rect;
    APTR                 clip = NULL;
    WORD                 r, x, y, x2, y2, i, cx, cy, c;
    WORD                 new_clockbmw, new_clockbmh;
    WORD                 clock_posx, clock_posy;
    WORD                 angle;

    r = (_mwidth(obj) - SHADOW_OFFX) / 2;
    y = (_mheight(obj) - SHADOW_OFFY) / 2;
    
    r = (r < y) ? r : y;
    
    new_clockbmw = r * 2 + 1 + SHADOW_OFFX;
    new_clockbmh = r * 2 + 1 + SHADOW_OFFY;
    
    clock_posx = _mleft(obj) + (_mwidth(obj) - new_clockbmw) / 2;
    clock_posy = _mtop(obj) + (_mheight(obj) - new_clockbmh) / 2;
    
    region = NewRegion();
    if (region)
    {
        rect.MinX = _left(obj);
        rect.MinY = _top(obj);
        rect.MaxX = _right(obj);
        rect.MaxY = _bottom(obj);
        
        OrRectRegion(region, &rect);
        
        rect.MinX = clock_posx;
        rect.MinY = clock_posy;
        rect.MaxX = clock_posx + new_clockbmw - 1;
        rect.MaxY = clock_posy + new_clockbmh - 1;
        
        ClearRectRegion(region, &rect);
        
        clip = MUI_AddClipRegion(muiRenderInfo(obj), region);
    }
    
    DoSuperMethodA(cl, obj, (Msg)msg);
  
    if (region)
    {
        MUI_RemoveClipRegion(muiRenderInfo(obj), clip);
    }
    
    if (!(msg->flags & (MADF_DRAWOBJECT | MADF_DRAWUPDATE))) return 0;
        
    if (!data->clockbm || (data->clockbmr != r))
    {
        if (data->clockbm)
        {
            WaitBlit();
            FreeBitMap(data->clockbm);
            FreeRaster(data->clockraster, data->clockbmw, data->clockbmh);
            data->clockraster = NULL;
        }

        data->clockbmw = new_clockbmw;
        data->clockbmh = new_clockbmh;
        
        data->clockbm = AllocBitMap(data->clockbmw,
                                    data->clockbmh,
                                    GetBitMapAttr(_rp(obj)->BitMap, BMA_DEPTH),
                                    BMF_MINPLANES,
                                    _rp(obj)->BitMap);

        if (!data->clockbm) return 0;
        
        data->clockraster = AllocRaster(data->clockbmw, data->clockbmh);
        if (!data->clockraster)
        {
            FreeBitMap(data->clockbm);
            data->clockbm = 0;
            return 0;
        }
        
        InitRastPort(&data->clockrp);
        data->clockrp.BitMap = data->clockbm;
        
        InitArea(&data->clockai, data->areabuf, sizeof(data->areabuf) / 5);
        data->clockrp.AreaInfo = &data->clockai;
        
        InitTmpRas(&data->clocktr, data->clockraster, RASSIZE(data->clockbmw, data->clockbmh));
        data->clockrp.TmpRas = &data->clocktr;
        
        data->clockbmr = r;
    }
    
    obj_rp = _rp(obj);
    _rp(obj) = &data->clockrp;

    DoMethod(obj, MUIM_DrawBackground, 0, 0, data->clockbmw , data->clockbmh, clock_posx, clock_posy, 0);
   
    cx = r + SHADOW_OFFX;
    cy = r + SHADOW_OFFY;
    
    SetDrMd(_rp(obj), JAM1);
    SetAPen(_rp(obj), _pens(obj)[MPEN_HALFSHADOW]);

    for(c = 0; c < 2; c++)
    {
        for(angle = 0, i = 0; angle < TURN; angle += TURN / 60, i++)
        {
            x = cx + cos_r(angle, r);
            y = cy - sin_r(angle, r);

            if ((i % 5) == 0)
            {
                x2 = cx + cos_r(angle, r * 90 / 100);
                y2 = cy - sin_r(angle, r * 90 / 100);
                Move(_rp(obj), x, y); Draw(_rp(obj), x2, y2);
            }
            else
            {
                WritePixel(_rp(obj), x, y);
            }
        }
        
        cx -= SHADOW_OFFX;
        cy -= SHADOW_OFFY;
        SetAPen(_rp(obj), _dri(obj)->dri_Pens[SHADOWPEN]);
    }
    
    cx += SHADOW_OFFX * 2;
    cy += SHADOW_OFFY * 2;
    
    SetAPen(_rp(obj), _pens(obj)[MPEN_HALFSHADOW]);
    
    for(c = 0; c < 2; c++)
    {
        WORD angle;

        /* one unit a minute; twelve o'clock is TURN / 4 */
        angle = TURN / 4 + TURN
            - (data->clockdata.hour % 12) * 60 - data->clockdata.min;
        
        if (c == 1)
        {
            if ((data->edithand == MUIV_Clock_EditHand_Hour) && data->frozen)
            {
                SetAPen(_rp(obj), (data->editpen == -1) ? _dri(obj)->dri_Pens[SHINEPEN] : data->editpen);
            }
            else
            {
                SetAPen(_rp(obj), _dri(obj)->dri_Pens[SHADOWPEN]);
            }
        }
            
        DrawHand(_rp(obj),
                 cx,
                 cy,
                 angle,
                 r * 6 / 100,
                 r * 60 / 100);

        angle = TURN / 4 + TURN - data->clockdata.min * (TURN / 60);

        if (c == 1)
        {
            if ((data->edithand == MUIV_Clock_EditHand_Minute) && data->frozen)
            {
                SetAPen(_rp(obj), (data->editpen == -1) ? _dri(obj)->dri_Pens[SHINEPEN] : data->editpen);
            }
            else
            {
                SetAPen(_rp(obj), _dri(obj)->dri_Pens[SHADOWPEN]);
            }
        }

        DrawHand(_rp(obj),
                 cx,
                 cy,
                 angle,
                 r * 4 / 100,
                 r * 85 / 100);
                 
        angle = TURN / 4 + TURN - data->clockdata.sec * (TURN / 60);

        if (c == 1)
        {
            if ((data->edithand == MUIV_Clock_EditHand_Second) && data->frozen)
            {
                SetAPen(_rp(obj), (data->editpen == -1) ? _dri(obj)->dri_Pens[SHINEPEN] : data->editpen);
            }
            else
            {
                SetAPen(_rp(obj), _dri(obj)->dri_Pens[SHADOWPEN]);
            }
        }

        DrawThinHand(_rp(obj), cx, cy, angle, r * 85 / 100);

        cx -= SHADOW_OFFX;
        cy -= SHADOW_OFFY;
        
    }
    
    _rp(obj) = obj_rp;

    BltBitMapRastPort(data->clockbm,
                      0,
                      0,
                      _rp(obj),
                      clock_posx,
                      clock_posy,
                      data->clockbmw,
                      data->clockbmh, 192);
    
    return 0;
}


IPTR Clock__MUIM_Clock_Timer(Class *cl, Object *obj, Msg msg)
{
    struct Clock_DATA *data;
    struct ClockData      cd;
    struct timeval        tv;
    
    data = INST_DATA(cl, obj);
    
    if (!data->frozen)
    {
        GetSysTime(&tv);
        Amiga2Date(tv.tv_secs, &cd);

        set(obj, MUIA_Clock_Time, &cd);
        set(obj, MUIA_Clock_Ticked, TRUE);
    }
    
    return 0;
}
