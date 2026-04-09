/**
 * @file median_filter_adc.c
 * @brief ESP32 ADC Median Filter Example (ESP-IDF)
 *
 * Features:
 *  - Oneshot ADC (no calibration)
 *  - esp_timer triggers ADC sampling every N ms into a FreeRTOS queue
 *  - A dedicated task computes median and logs every N*M ms
 *
 * Wiring: Connect a signal/sensor to GPIO33.
 * Standard OTTO sensor module connected to GPIO33 is the line follower sensor.
 *
 */

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_timer.h"
#include "esp_adc/adc_oneshot.h"
#include "soc/adc_channel.h" // for ADC1_GPIO33_CHANNEL
#include "esp_log.h"

/**********************/
/* Configuration      */
/**********************/
#define SAMPLE_INTERVAL_MS 10           /* Sample every 10 ms      */
#define FILTER_WINDOW 7                 /* Compute median every 70 ms (7 × 10 ms) */
#define ADC_CHANNEL ADC1_GPIO33_CHANNEL /* GPIO34 on most ESP32    */
#define ADC_UNIT ADC_UNIT_1
#define ADC_BITWIDTH ADC_BITWIDTH_12
#define ADC_ATTEN ADC_ATTEN_DB_12 /* 0–3.3 V range           */
#define QUEUE_DEPTH 32            /* Raw sample queue size   */
#define TAG "ADC_FILTER"

/**********************/
/* Globals            */
/**********************/
static QueueHandle_t s_raw_queue;
static adc_oneshot_unit_handle_t s_adc_handle;
static esp_timer_handle_t s_timer_handle;

/**********************/
/* Helper functions   */
/**********************/
/**
 * Simple insertion sort used on the working array.
 */
static void insertion_sort(int *arr, int len)
{
    /* add code here */
    // sort and median code to be added
    {
        for (int i =1; i < len; i++){

        }
    }
}

/**
 * Compute median of `len` values (modifies a local copy).
 */
static int compute_median(const int *samples, int len)
{
    int buf[FILTER_WINDOW];
    memcpy(buf, samples, len * sizeof(int));
    /* add code here */

    return buf[len/2]; // remember to add int type cast 
}

/**********************/
/* Timer Callbacks    */
/**********************/
/**
 * Called by esp_timer every SAMPLE_INTERVAL_MS milliseconds.
 * Reads one ADC sample and pushes it onto the queue.
 */
static void timer_callback(void *arg)
{
    int raw = 0;
    BaseType_t higher_prio_woken = pdFALSE;

    /* Read raw ADC value */
    adc_oneshot_read(s_adc_handle, ADC_CHANNEL, &raw);

    /* Push to queue */
    xQueueSendFromISR(s_raw_queue, &raw, &higher_prio_woken);
}

/**********************/
/* Processing Task    */
/**********************/
/**
 * Collects FILTER_WINDOW raw readings from the queue,
 * then computes and logs the median.
 */
static void filter_task(void *pvParameters)
{
    int samples[FILTER_WINDOW];

    ESP_LOGI(TAG, "Filter task started (window = %d samples, %d ms)",
             FILTER_WINDOW, FILTER_WINDOW * SAMPLE_INTERVAL_MS);

    while (1)
    {
        /* Accumulate a full window of raw samples */
        for (int i = 0; i < FILTER_WINDOW; i++)
        {
            xQueueReceive(s_raw_queue, &samples[i], portMAX_DELAY);
        }

        /* Compute median */
        int median = compute_median(samples, FILTER_WINDOW);

        /* Log raw values and median */
        char raw_buf[FILTER_WINDOW * 6 + 4];
        int pos = 0;
        for (int i = 0; i < FILTER_WINDOW; i++)
        {
            pos += snprintf(raw_buf + pos, sizeof(raw_buf) - pos,
                            "%d%s", samples[i], (i < FILTER_WINDOW - 1) ? ", " : "");
        }

        ESP_LOGI(TAG, "Raw samples: [%s]", raw_buf);
        ESP_LOGI(TAG, "Median: %d", median);
        ESP_LOGI(TAG, "---");
    }
}

/***************************/
/* Application Entry Point */
/***************************/
void app_main(void)
{
    ESP_LOGI(TAG, "Initializing ADC...");

    /* ── 1. ADC oneshot unit ── */
    adc_oneshot_unit_init_cfg_t unit_cfg = {
        .unit_id = ADC_UNIT,
    };
    adc_oneshot_new_unit(&unit_cfg, &s_adc_handle);

    adc_oneshot_chan_cfg_t chan_cfg = {
        .bitwidth = ADC_BITWIDTH,
        .atten = ADC_ATTEN,
    };
    adc_oneshot_config_channel(s_adc_handle, ADC_CHANNEL, &chan_cfg);

    /* ── 2. Queue ── */
    s_raw_queue = xQueueCreate(QUEUE_DEPTH, sizeof(int));

    /* ── 3. Processing task ── */
    xTaskCreate(filter_task, "filter", 2048, NULL, 5, NULL);

    /* ── 4. esp_timer ── */
    esp_timer_create_args_t timer_args = {
        .callback = timer_callback,
        .name = "adc_sampling",
    };
    esp_timer_create(&timer_args, &s_timer_handle);
    esp_timer_start_periodic(s_timer_handle, SAMPLE_INTERVAL_MS * 1000);

    ESP_LOGI(TAG, "Sampling started (every %d ms)", SAMPLE_INTERVAL_MS);
}