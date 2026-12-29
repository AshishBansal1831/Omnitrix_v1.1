/*
 * gui_task.cpp
 *
 *  Created on: 18-Jul-2026
 *      Author: ashish
 */
#include <stdio.h>
#include <atomic>
#include "gc9a01a_spi.hpp"
#include "Omnitrix.hpp"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

#include "lvgl.h"
#include "src/hal/lv_hal_tick.h"

extern QueueHandle_t guiPrintSampleQ;

void clock_timer_cb(lv_timer_t *timer);

struct ClockContext {
    lv_obj_t *label = nullptr;
    uint32_t total_seconds = 12U * 3600U + 60U;  // 12:01:00
    char buf[16] = "12:01:00";
};

void format_12h_clock(uint32_t sec, char *out, size_t out_size)
{
    const uint32_t day_sec = sec % 86400U;
    const uint32_t hour24 = day_sec / 3600U;
    const uint32_t minute = (day_sec % 3600U) / 60U;
    const uint32_t second = day_sec % 60U;

    const char *ampm = (hour24 >= 12U) ? "PM" : "AM";
    uint32_t hour12 = hour24 % 12U;
    if (hour12 == 0U) {
        hour12 = 12U;
    }

    snprintf(out, out_size, "%02u:%02u:%02u %s",
                  static_cast<unsigned>(hour12),
                  static_cast<unsigned>(minute),
                  static_cast<unsigned>(second),
                  ampm);
}

struct frontScreen
{
	lv_obj_t *screen = nullptr;
	ClockContext ctx{};

	void load_screen();

	void create_digital_clock()
	{
		ctx.total_seconds = 12U * 3600U + 60U;

		ctx.label = lv_label_create(screen);
		lv_obj_center(ctx.label);
		lv_obj_set_style_text_color(ctx.label, lv_color_make(120, 255, 140), LV_PART_MAIN | LV_STATE_DEFAULT);

		format_12h_clock(ctx.total_seconds, ctx.buf, sizeof(ctx.buf));
		lv_label_set_text_static(ctx.label, ctx.buf);
		lv_obj_set_style_text_font(ctx.label, &lv_font_montserrat_18, 0);


		lv_timer_create(clock_timer_cb, 1000, this);
	}

	void add_circular_green_edge_glow()
	{
	    lv_obj_set_style_bg_color(screen, lv_color_make(0, 0, 0), 0);
	    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);

	    // Outer glow ring
	    lv_obj_t * glow = lv_obj_create(screen);
	    lv_obj_remove_style_all(glow);
	    lv_obj_set_size(glow, 236, 236);
	    lv_obj_center(glow);
	    lv_obj_clear_flag(glow, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);

	    lv_obj_set_style_radius(glow, LV_RADIUS_CIRCLE, 0);
	    lv_obj_set_style_border_color(glow, lv_color_make(120, 255, 140), 0);
	    lv_obj_set_style_border_width(glow, 4, 0);
	    lv_obj_set_style_border_opa(glow, LV_OPA_70, 0);

	    // Soft inner-ish bloom via shadow
	    lv_obj_set_style_shadow_color(glow, lv_color_make(250, 255, 70), 0);
//	    lv_obj_set_style_shadow_width(glow, 28, 0);
	    lv_obj_set_style_shadow_spread(glow, 6, 0);
	    lv_obj_set_style_shadow_opa(glow, LV_OPA_40, 0);

	    // Keep it behind interactive widgets if needed, or on top with non-clickable flags
	    lv_obj_move_background(glow);
	}


};

frontScreen FrontScreen;

void clock_timer_cb(lv_timer_t *timer)
{
	ClockContext &ctx = FrontScreen.ctx;
	ctx.total_seconds = (ctx.total_seconds + 1U) % 86400U;
	format_12h_clock(ctx.total_seconds, ctx.buf, sizeof(ctx.buf));
	lv_label_set_text_static(ctx.label, ctx.buf);
}

extern GC9A01A tft;
extern const uint8_t omnitrix_data[];
extern TaskHandle_t xGuiTaskHandle;
extern void handleOmniWatch();

constexpr uint16_t LCD_WIDTH       = 240;
constexpr uint16_t LCD_HEIGHT      = 240;
constexpr uint16_t DRAW_BUF_ROWS   = 10;
constexpr uint8_t  GRID_ITEM_COUNT = 6;

enum class AppScreenMode : uint8_t {
    LVGL_UI,
    OMNITRIX_CHARGE_MODE
};

extern UserInput Input;

lv_indev_t * keypad_indev          = nullptr;
lv_group_t * main_navigation_group = nullptr;
lv_disp_drv_t * current_disp_drv   = nullptr;

lv_obj_t * grid_screen        = nullptr;
lv_obj_t * omni_status_screen = nullptr;
lv_obj_t * back_btn           = nullptr;
lv_obj_t * menu_title_label   = nullptr;

using lv_event_cb_t = void (*)(lv_event_t *);

static void imu_data_clicked_cb(lv_event_t * e);
static void menu_item_event_cb(lv_event_t * e);
static void charge_btn_clicked_cb(lv_event_t * e);
static void back_btn_clicked_cb(lv_event_t * e);

struct menu_items {
    const char * name = nullptr;
    const char * icon = nullptr;
    lv_event_cb_t on_click = nullptr;
};

menu_items Items[GRID_ITEM_COUNT] = {
    { "IMU DATA",   LV_SYMBOL_REFRESH,   imu_data_clicked_cb    },
    { "OMNITRIX",   LV_SYMBOL_CHARGE,    charge_btn_clicked_cb  },
    { "SETTINGS",   LV_SYMBOL_SETTINGS,  nullptr     },
    { "ALGORITHM",  LV_SYMBOL_GPS,       nullptr     },
    { "COMMS LINK", LV_SYMBOL_BLUETOOTH, nullptr     },
    { "SHUTDOWN",   LV_SYMBOL_BACKSPACE, back_btn_clicked_cb    },
};

static void imu_view_timer_cb(lv_timer_t *timer);
static void imu_view_exit_cb(lv_event_t * e);
extern std::atomic<bool> displaySample;
struct s_imu_screen_t
{
	lv_obj_t *screen = nullptr;
	lv_obj_t *accLabel = nullptr;
	lv_obj_t *gyroLabel = nullptr;

	float acc[3];
	float gyro[3];
	/* Fire every 1000 ms */
	lv_timer_t *timer = nullptr;
	uint32_t Tick = 0;

	void load_screen()
	{
		if (screen != nullptr)
		{
			if (timer != nullptr) {
				lv_timer_resume(timer);
			}
			if (main_navigation_group != nullptr && accLabel != nullptr) {
				lv_group_remove_all_objs(main_navigation_group);
				lv_group_add_obj(main_navigation_group, accLabel);
				lv_group_focus_obj(accLabel);
			}
			displaySample.store(true, std::memory_order_release);
			lv_scr_load(screen);
			return;
		}

		screen = lv_obj_create(nullptr);
		timer = lv_timer_create(imu_view_timer_cb, 20, this);
		accLabel = lv_label_create(screen);
		lv_obj_set_style_bg_color(screen, lv_color_black(), LV_PART_MAIN);
		lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, LV_PART_MAIN);

		lv_obj_center(accLabel);
		lv_obj_set_style_text_color(accLabel, lv_color_make(120, 255, 140), LV_PART_MAIN | LV_STATE_DEFAULT);
		lv_label_set_text_static(accLabel, "");

		lv_obj_add_flag(accLabel, LV_OBJ_FLAG_CLICKABLE);
		lv_obj_add_event_cb(accLabel, imu_view_exit_cb, LV_EVENT_CLICKED, this);

		if (main_navigation_group != nullptr && accLabel != nullptr)
		{
			lv_group_remove_all_objs(main_navigation_group);
			lv_group_add_obj(main_navigation_group, accLabel);
			lv_group_focus_obj(accLabel);
		}

		displaySample.store(true, std::memory_order_release);
		lv_scr_load(screen);
	}
};
s_imu_screen_t imuScreen;

TaskHandle_t xGuiTaskHandle = NULL;

volatile AppScreenMode g_screen_mode = AppScreenMode::LVGL_UI;

void init_lvgl_system();
void register_hardware_buttons();

// LVGL callbacks
void my_display_flush_cb(lv_disp_drv_t * disp_drv, const lv_area_t * area, lv_color_t * color_p);
void my_keypad_read_cb(lv_indev_drv_t * indev_drv, lv_indev_data_t * data);
static void menu_item_event_cb(lv_event_t * e);
static void grid_focus_cb(lv_event_t * e);
static void charge_btn_clicked_cb(lv_event_t * e);
static void back_to_grid_cb(lv_event_t * e);

// UI screen builders
void create_retro_phone_menu();
void create_retro_grid_menu();
void create_omni_status_screen();
static void create_imu_screen(void);

bool first = true;

void gui_task(void *arguments)
{
    xGuiTaskHandle = xTaskGetCurrentTaskHandle();
    xTaskNotifyStateClear(NULL);

    tft.init();
    vTaskDelay(pdMS_TO_TICKS(10));
    uint32_t ulDummy;
    xTaskNotifyWait(0xFFFFFFFF, 0xFFFFFFFF, &ulDummy, 0);

    init_lvgl_system();

	register_hardware_buttons();

	FrontScreen.load_screen();

	lv_tick_inc(10);
	lv_timer_handler();

	TickType_t last_tick = xTaskGetTickCount();

	guiPrintSampleQ = xQueueCreate(2, sizeof(float) * 6);

    // Keep the task alive or let it process background UI updates
    while(1)
    {
    	TickType_t now = xTaskGetTickCount();
		uint32_t elapsed_ms = (now - last_tick) * portTICK_PERIOD_MS;
		last_tick = now;

		if (g_screen_mode == AppScreenMode::LVGL_UI) {
			if (elapsed_ms > 0) {
				lv_tick_inc(elapsed_ms);
				lv_timer_handler();
			}
		} else {
			handleOmniWatch();
		}

		vTaskDelay(pdMS_TO_TICKS(5));
    }
}

void my_display_flush_cb(lv_disp_drv_t * disp_drv, const lv_area_t * area, lv_color_t * color_p)
{
    HAL_GPIO_TogglePin(GPIOD, GPIO_PIN_12);
    if(!first)
    {
    	tft.dma_wait();
    }
    else
    {
    	first = false;
    }

    const uint16_t width        = static_cast<uint16_t>((area->x2 - area->x1) + 1);
    const uint16_t height       = static_cast<uint16_t>((area->y2 - area->y1) + 1);
    const uint32_t total_pixels = static_cast<uint32_t>(width) * height;

    tft.cs_low();
    tft.set_window(area->x1, area->y1, area->x2, area->y2);
    tft.begin_write();

    current_disp_drv = disp_drv;

    if (HAL_SPI_Transmit_DMA(&hspi1, reinterpret_cast<uint8_t *>(color_p), total_pixels * 2) != HAL_OK)
    {
        tft.cs_high();
        current_disp_drv = nullptr;
        lv_disp_flush_ready(disp_drv);
    }
    HAL_GPIO_TogglePin(GPIOD, GPIO_PIN_13);
}

static lv_color_t buf1[LCD_WIDTH * DRAW_BUF_ROWS];
void init_lvgl_system()
{
    lv_init();

    static lv_disp_draw_buf_t draw_buf;
    lv_disp_draw_buf_init(&draw_buf, buf1, nullptr, LCD_WIDTH * DRAW_BUF_ROWS);

    static lv_disp_drv_t disp_drv;
    lv_disp_drv_init(&disp_drv);
    disp_drv.hor_res  = LCD_WIDTH;
    disp_drv.ver_res  = LCD_HEIGHT;
    disp_drv.flush_cb = my_display_flush_cb;
    disp_drv.draw_buf = &draw_buf;

    lv_disp_drv_register(&disp_drv);
}

void my_keypad_read_cb(lv_indev_drv_t * indev_drv, lv_indev_data_t * data)
{
    (void)indev_drv;
    static uint32_t last_key = 0;

    if (HAL_GPIO_ReadPin(LEFT_ROT_BUTTON_GPIO_Port, LEFT_ROT_BUTTON_Pin) == GPIO_PIN_RESET)
    {
        data->state = LV_INDEV_STATE_PRESSED;
        last_key    = LV_KEY_PREV;
    }
    else if (HAL_GPIO_ReadPin(RIGHT_ROT_BUTTON_GPIO_Port, RIGHT_ROT_BUTTON_Pin) == GPIO_PIN_RESET)
    {
        data->state = LV_INDEV_STATE_PRESSED;
        last_key    = LV_KEY_NEXT;
    }
    else if (HAL_GPIO_ReadPin(ACTIVITY_BUTTON_GPIO_Port, ACTIVITY_BUTTON_Pin) == GPIO_PIN_RESET)
    {
        data->state = LV_INDEV_STATE_PRESSED;
        last_key    = LV_KEY_ENTER;
    }
    else
    {
        data->state = LV_INDEV_STATE_RELEASED;
        last_key    = 0;
    }

    data->key = last_key;
}

void register_hardware_buttons()
{
    static lv_indev_drv_t indev_drv;
    lv_indev_drv_init(&indev_drv);
    indev_drv.type    = LV_INDEV_TYPE_KEYPAD;
    indev_drv.read_cb = my_keypad_read_cb;

    keypad_indev = lv_indev_drv_register(&indev_drv);

    main_navigation_group = lv_group_create();
    lv_group_set_default(main_navigation_group);
    lv_indev_set_group(keypad_indev, main_navigation_group);
}

static void menu_item_event_cb(lv_event_t * e)
{
    lv_obj_t * btn  = lv_event_get_target(e);
//    const char * txt = lv_list_get_btn_text(lv_obj_get_parent(btn), btn);
}

static void grid_focus_cb(lv_event_t * e)
{
    lv_obj_t * btn       = lv_event_get_target(e);
    const uint32_t index = lv_obj_get_index(btn);

    if (index < GRID_ITEM_COUNT)
    {
        lv_label_set_text(menu_title_label, Items[index].name);
    }
}

static void charge_btn_clicked_cb(lv_event_t * e)
{
    (void)e;
//    create_omni_status_screen();
    g_screen_mode = AppScreenMode::OMNITRIX_CHARGE_MODE;
}

static void back_btn_clicked_cb(lv_event_t * e)
{
	(void)e;

	FrontScreen.load_screen();
}

static void imu_data_clicked_cb(lv_event_t * e)
{
	// Call the create
	create_imu_screen();
}

static void back_to_grid_cb(lv_event_t * e)
{
    (void)e;
    if (grid_screen != nullptr)
    {
        lv_scr_load(grid_screen);
    }
}

static void front_activity_cb(lv_event_t * e)
{
    (void)e;
    if (lv_scr_act() != FrontScreen.screen) {
        return;
    }
    create_retro_grid_menu();
}


void create_retro_phone_menu()
{
    lv_obj_t * scr = lv_scr_act();
    lv_obj_set_style_bg_color(scr, lv_color_make(0, 0, 0), 0);

    lv_obj_t * listMenu = lv_list_create(scr);
    lv_obj_set_size(listMenu, 200, 210);
    lv_obj_center(listMenu);
    lv_obj_set_style_radius(listMenu, 0, 0);
    lv_obj_set_style_border_width(listMenu, 1, 0);

    struct ListEntry {
        const char * icon;
        const char * text;
    };

    const ListEntry entries[] = {
        { LV_SYMBOL_IMAGE,    "SELECT ALIEN"    },
        { LV_SYMBOL_CHARGE,   "OMNI STATUS"     },
        { LV_SYMBOL_SETTINGS, "SYSTEM SETTINGS" },
        { LV_SYMBOL_POWER,    "SHUTDOWN"        },
        { LV_SYMBOL_POWER,    "Extra 1"         },
        { LV_SYMBOL_POWER,    "Extra 2"         },
        { LV_SYMBOL_POWER,    "Extra 3"         },
        { LV_SYMBOL_POWER,    "Extra 4"         },
    };

    for (const auto & entry : entries)
    {
        lv_obj_t * btn = lv_list_add_btn(listMenu, entry.icon, entry.text);
        lv_obj_add_event_cb(btn, menu_item_event_cb, LV_EVENT_CLICKED, nullptr);
    }
}

void create_retro_grid_menu()
{
    if (grid_screen != nullptr)
    {
    	lv_obj_del(grid_screen);
    }

    grid_screen = lv_obj_create(nullptr);
    lv_group_remove_all_objs(main_navigation_group);
    lv_obj_set_style_bg_color(grid_screen, lv_color_make(0, 0, 0), 0);

    menu_title_label = lv_label_create(grid_screen);
    lv_label_set_text(menu_title_label, "OMNITRIX");
    lv_obj_set_style_text_color(menu_title_label, lv_color_make(0, 255, 0), 0);
    lv_obj_align(menu_title_label, LV_ALIGN_TOP_MID, 0, 15);

    lv_obj_t * grid_container = lv_obj_create(grid_screen);
    lv_obj_set_size(grid_container, 210, 170);
    lv_obj_align(grid_container, LV_ALIGN_BOTTOM_MID, 0, -10);
    lv_obj_set_style_pad_all(grid_container, 5, 0);
    lv_obj_set_style_border_width(grid_container, 0, 0);
    lv_obj_set_style_bg_opa(grid_container, LV_OPA_TRANSP, 0);
    lv_obj_set_flex_flow(grid_container, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_flex_align(grid_container, LV_FLEX_ALIGN_SPACE_EVENLY, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    for (int i = 0; i < GRID_ITEM_COUNT; i++)
    {
        lv_obj_t * icon_btn = lv_btn_create(grid_container);
        lv_obj_set_size(icon_btn, 55, 55);
        lv_obj_set_style_radius(icon_btn, 8, LV_PART_MAIN);

        // Default (unfocused): dark Omnitrix green + subtle green border
        lv_obj_set_style_bg_color(icon_btn, lv_color_make(0, 65, 0), LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_border_color(icon_btn, lv_color_make(0, 140, 0), LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_border_width(icon_btn, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_shadow_width(icon_btn, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

        // Focused: bright green background + crisp highlight border
        lv_obj_set_style_bg_color(icon_btn, lv_color_make(0, 220, 0), LV_PART_MAIN | LV_STATE_FOCUSED);
        lv_obj_set_style_border_color(icon_btn, lv_color_make(180, 255, 180), LV_PART_MAIN | LV_STATE_FOCUSED);
        lv_obj_set_style_border_width(icon_btn, 2, LV_PART_MAIN | LV_STATE_FOCUSED);
        lv_obj_set_style_outline_width(icon_btn, 0, LV_PART_MAIN | LV_STATE_FOCUSED);

        lv_obj_t * label = lv_label_create(icon_btn);
        lv_label_set_text(label, Items[i].icon);
        lv_obj_center(label);

        // Contrast: bright text on dark green default, dark text on bright green focus
        lv_obj_set_style_text_color(label, lv_color_make(180, 255, 180), LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_text_color(label, lv_color_make(0, 25, 0), LV_PART_MAIN | LV_STATE_FOCUSED);

        lv_obj_add_event_cb(icon_btn, grid_focus_cb, LV_EVENT_FOCUSED, nullptr);

        if(Items[i].on_click != nullptr)
        {
        	lv_obj_add_event_cb(icon_btn, Items[i].on_click, LV_EVENT_CLICKED, nullptr);
        }

        if (main_navigation_group != nullptr)
        {
            lv_group_add_obj(main_navigation_group, icon_btn);
        }
    }

    if (main_navigation_group != nullptr && lv_obj_get_child_cnt(grid_container) > 0)
    {
        lv_group_focus_obj(lv_obj_get_child(grid_container, 0));
    }

    lv_scr_load(grid_screen);
}

void create_omni_status_screen()
{
    if (omni_status_screen != nullptr)
    {
        if (back_btn != nullptr)
        {
            lv_group_focus_obj(back_btn);
        }
        lv_scr_load(omni_status_screen);
        return;
    }

    omni_status_screen = lv_obj_create(nullptr);
    lv_obj_set_style_bg_color(omni_status_screen, lv_color_make(0, 0, 0), 0);

    lv_obj_t * title = lv_label_create(omni_status_screen);
    lv_label_set_text(title, "OMNI STATUS");
    lv_obj_set_style_text_color(title, lv_color_make(0, 255, 0), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 25);

    lv_obj_t * info = lv_label_create(omni_status_screen);
    lv_label_set_text(info, "CORE: NOMINAL");
    lv_obj_set_style_text_color(info, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(info);

    back_btn = lv_btn_create(omni_status_screen);
    lv_obj_set_size(back_btn, 90, 36);
    lv_obj_align(back_btn, LV_ALIGN_BOTTOM_MID, 0, -20);

    lv_obj_t * back_label = lv_label_create(back_btn);
    lv_label_set_text(back_label, "BACK");
    lv_obj_center(back_label);

    lv_obj_add_event_cb(back_btn, back_to_grid_cb, LV_EVENT_CLICKED, nullptr);

    lv_group_focus_obj(back_btn);
    lv_scr_load(omni_status_screen);
}

static void create_imu_screen(void)
{
	imuScreen.load_screen();
}

static void imu_view_exit_cb(lv_event_t * e)
{
	displaySample.store(false, std::memory_order_release);
	lv_timer_pause(imuScreen.timer);
	create_retro_grid_menu();
}

static void imu_view_timer_cb(lv_timer_t *timer)
{
    auto *ctx = static_cast<s_imu_screen_t *>(timer->user_data);
    if (ctx == nullptr || ctx->accLabel == nullptr) {
        return;
    }

    if(guiPrintSampleQ == nullptr)
    {
    	lv_label_set_text_static(ctx->accLabel, "Q NOT INIT");
		return;
    }

    float sample[6] = {0};
    bool got_sample = false;

    if (guiPrintSampleQ != nullptr) {
        while (xQueueReceive(guiPrintSampleQ, sample, 0) == pdTRUE) {
            got_sample = true;
        }
    }

    if (!got_sample && (HAL_GetTick() - ctx->Tick) > 50) {
        lv_label_set_text_static(ctx->accLabel, "NO DATA SAMPLED");
        return;
    }

    ctx->Tick = HAL_GetTick();

    for (int i = 0; i < 3; ++i) {
        ctx->acc[i]  = sample[i];
        ctx->gyro[i] = sample[i + 3];
    }

    static char imu_buf[96];
    snprintf(imu_buf, sizeof(imu_buf),
             "A: %.2f %.2f %.2f\nG: %.1f %.1f %.1f",
             ctx->acc[0], ctx->acc[1], ctx->acc[2],
             ctx->gyro[0], ctx->gyro[1], ctx->gyro[2]);
    lv_label_set_text_static(ctx->accLabel, imu_buf);
}


void frontScreen::load_screen()
{
    if (this->screen == nullptr)
    {
    	screen = lv_obj_create(nullptr);
    	add_circular_green_edge_glow();
        create_digital_clock();
        lv_obj_add_flag(ctx.label, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(ctx.label, front_activity_cb, LV_EVENT_CLICKED, this);
    }

    if (main_navigation_group != nullptr && ctx.label != nullptr)
    {
        lv_group_remove_all_objs(main_navigation_group);
        lv_group_add_obj(main_navigation_group, ctx.label);
        lv_group_focus_obj(ctx.label);
    }

    lv_scr_load(this->screen);
}

void exit_omnitrix_to_lvgl(States &current_state)
{
    current_state = States::CHANGE_TO_NORMAL_SCREEN;
    Input = UserInput::NONE;

    tft.dma_wait();
    g_screen_mode = AppScreenMode::LVGL_UI;
    first = true;

    if (grid_screen != NULL)
    {
        lv_scr_load(grid_screen);
        lv_obj_invalidate(grid_screen);
    }
}

extern "C" void HAL_SPI_TxCpltCallback(SPI_HandleTypeDef * hspi)
{
	BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    if (hspi == &hspi1)
    {
//    	tft.cs_high();

		if (xGuiTaskHandle != NULL)
		{
			// Use xTaskNotifyFromISR to match xTaskNotifyWait
			xTaskNotifyFromISR(
					xGuiTaskHandle,
					0x01,               // Set Bit 0
					eSetBits,
					&xHigherPriorityTaskWoken
			);
		}

		// Context switch inside the ISR if the GUI task has a higher priority than the interrupted task
		portYIELD_FROM_ISR(xHigherPriorityTaskWoken);

		if (current_disp_drv != nullptr)
		{
			lv_disp_drv_t * drv = current_disp_drv;
			current_disp_drv = nullptr;
			lv_disp_flush_ready(drv);
		}
    }
}
