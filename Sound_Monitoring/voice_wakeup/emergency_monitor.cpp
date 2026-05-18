// emergency_monitor.cpp
// 紧急情况关键词监测系统 - C++ 版本
// 使用 sherpa-onnx C API 和 ALSA 进行实时音频采集

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <time.h>
#include <unistd.h>
#include <alsa/asoundlib.h>
#include "sherpa-onnx/c-api/c-api.h"

// 全局变量
static volatile int keep_running = 1;
static FILE *log_file = NULL;

// 信号处理函数
void signal_handler(int sig) {
    keep_running = 0;
    printf("\n\n收到停止信号，正在关闭...\n");
}

// 获取当前时间字符串
void get_timestamp(char *buffer, size_t size) {
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    strftime(buffer, size, "%Y-%m-%d %H:%M:%S", t);
}

// 记录紧急事件
void log_emergency_event(const char *keyword) {
    char timestamp[64];
    get_timestamp(timestamp, sizeof(timestamp));

    // 控制台输出
    printf("\n============================================================\n");
    printf("🚨🚨🚨 紧急警报 🚨🚨🚨\n");
    printf("============================================================\n");
    printf("时间: %s\n", timestamp);
    printf("关键词: %s\n", keyword);
    printf("============================================================\n\n");

    // 写入日志文件
    if (log_file) {
        fprintf(log_file, "[%s] 🚨 检测到紧急关键词: %s\n", timestamp, keyword);
        fflush(log_file);
    }

    // 可以在这里添加其他警报机制：
    // - 播放警报声
    // - 发送通知
    // - 触发其他系统
}

// 创建紧急关键词文件
int create_emergency_keywords_file(const char *filename) {
    FILE *f = fopen(filename, "w");
    if (!f) {
        fprintf(stderr, "无法创建关键词文件: %s\n", filename);
        return -1;
    }

    // 定义紧急/异常关键词
    const char *keywords[] = {
        "d ǎ j ià @打架",
        "j iù m ìng @救命",
        "j iù j iù w ǒ @救救我",
        "b āng b āng m áng @帮帮忙",
        "b āng zh ù w ǒ @帮助我",
        "b ào j ǐng @报警",
        "y āo y āo l íng @幺幺零",
        "y ī y ī l íng @一一零",
        "j iào j ǐng ch á @叫警察",
        "y ǒu r én @有人",
        "t íng zh ǐ @停止",
        "b ú y ào @不要",
        "z ǒu k āi @走开",
        "f àng k āi w ǒ @放开我",
        "w ēi x iǎn @危险",
        "t āo p ǎo @逃跑",
        "zh uī w ǒ @追我",
        "g ōng j ī @攻击",
        "sh ā r én @杀人",
        "q iǎng j ié @抢劫",
        "t ōu d ào @偷盗",
        "h uǒ z āi @火灾",
        "zh áo h uǒ @着火",
        "l òu q ì @漏气",
        "zh ōng d ú @中毒",
        "sh òu sh āng @受伤",
        "ch ū x uè @出血",
        "h ūn d ǎo @昏倒",
        "x īn z àng b ìng @心脏病",
        "j í j iù @急救",
        NULL
    };

    for (int i = 0; keywords[i] != NULL; i++) {
        fprintf(f, "%s\n", keywords[i]);
    }

    fclose(f);
    return 0;
}

// 打印监测的关键词
void print_monitored_keywords() {
    printf("\n==========================================================\n");
    printf("🚨 监测的紧急/异常关键词：\n");
    printf("============================================================\n\n");

    printf("【暴力/求救】\n");
    printf("   - 打架、救命、救救我、帮帮忙、帮助我\n");
    printf("   - 停止、不要、走开、放开我、攻击、杀人\n\n");

    printf("【报警相关】\n");
    printf("   - 报警、幺幺零(110)、一一零(110)、叫警察\n\n");

    printf("【犯罪相关】\n");
    printf("   - 抢劫、偷盗、追我\n\n");

    printf("【灾害相关】\n");
    printf("   - 危险、火灾、着火、漏气\n\n");

    printf("【医疗急救】\n");
    printf("   - 中毒、受伤、出血、昏倒、心脏病、急救\n\n");
}

int main(int argc, char *argv[]) {
    // 设置信号处理
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);

    // 打开日志文件
    log_file = fopen("emergency_log.txt", "a");
    if (!log_file) {
        fprintf(stderr, "警告: 无法打开日志文件\n");
    }

    printf("\n============================================================\n");
    printf("🚨 初始化紧急情况监测系统...\n");
    printf("============================================================\n");

    // 创建关键词文件
    const char *keywords_file = "emergency_keywords_temp.txt";
    if (create_emergency_keywords_file(keywords_file) != 0) {
        return -1;
    }

    // 配置 sherpa-onnx
    SherpaOnnxKeywordSpotterConfig config;
    memset(&config, 0, sizeof(config));

    config.model_config.transducer.encoder =
        "./sherpa-onnx/sherpa-onnx-kws-zipformer-wenetspeech-3.3M-2024-01-01/encoder-epoch-12-avg-2-chunk-16-left-64.onnx";
    config.model_config.transducer.decoder =
        "./sherpa-onnx/sherpa-onnx-kws-zipformer-wenetspeech-3.3M-2024-01-01/decoder-epoch-12-avg-2-chunk-16-left-64.onnx";
    config.model_config.transducer.joiner =
        "./sherpa-onnx/sherpa-onnx-kws-zipformer-wenetspeech-3.3M-2024-01-01/joiner-epoch-12-avg-2-chunk-16-left-64.onnx";
    config.model_config.tokens =
        "./sherpa-onnx/sherpa-onnx-kws-zipformer-wenetspeech-3.3M-2024-01-01/tokens.txt";

    config.model_config.provider = "cpu";
    config.model_config.num_threads = 2;
    config.model_config.debug = 0;
    config.keywords_file = keywords_file;

    // 创建关键词检测器
    const SherpaOnnxKeywordSpotter *kws = SherpaOnnxCreateKeywordSpotter(&config);
    if (!kws) {
        fprintf(stderr, "❌ 创建关键词检测器失败\n");
        remove(keywords_file);
        if (log_file) fclose(log_file);
        return -1;
    }

    printf("✅ 模型加载成功！\n");
    print_monitored_keywords();

    // 创建音频流
    const SherpaOnnxOnlineStream *stream = SherpaOnnxCreateKeywordStream(kws);
    if (!stream) {
        fprintf(stderr, "❌ 创建音频流失败\n");
        SherpaOnnxDestroyKeywordSpotter(kws);
        remove(keywords_file);
        if (log_file) fclose(log_file);
        return -1;
    }

    // 配置 ALSA
    snd_pcm_t *capture_handle;
    snd_pcm_hw_params_t *hw_params;
    int err;

    const char *device = "default";
    unsigned int sample_rate = 16000;
    int channels = 1;

    // 打开 ALSA 设备
    if ((err = snd_pcm_open(&capture_handle, device, SND_PCM_STREAM_CAPTURE, 0)) < 0) {
        fprintf(stderr, "❌ 无法打开音频设备 %s: %s\n", device, snd_strerror(err));
        SherpaOnnxDestroyOnlineStream(stream);
        SherpaOnnxDestroyKeywordSpotter(kws);
        remove(keywords_file);
        if (log_file) fclose(log_file);
        return -1;
    }

    // 分配硬件参数结构
    snd_pcm_hw_params_alloca(&hw_params);
    snd_pcm_hw_params_any(capture_handle, hw_params);
    snd_pcm_hw_params_set_access(capture_handle, hw_params, SND_PCM_ACCESS_RW_INTERLEAVED);
    snd_pcm_hw_params_set_format(capture_handle, hw_params, SND_PCM_FORMAT_S16_LE);
    snd_pcm_hw_params_set_rate_near(capture_handle, hw_params, &sample_rate, 0);
    snd_pcm_hw_params_set_channels(capture_handle, hw_params, channels);

    if ((err = snd_pcm_hw_params(capture_handle, hw_params)) < 0) {
        fprintf(stderr, "❌ 无法设置硬件参数: %s\n", snd_strerror(err));
        snd_pcm_close(capture_handle);
        SherpaOnnxDestroyOnlineStream(stream);
        SherpaOnnxDestroyKeywordSpotter(kws);
        remove(keywords_file);
        if (log_file) fclose(log_file);
        return -1;
    }

    if ((err = snd_pcm_prepare(capture_handle)) < 0) {
        fprintf(stderr, "❌ 无法准备音频接口: %s\n", snd_strerror(err));
        snd_pcm_close(capture_handle);
        SherpaOnnxDestroyOnlineStream(stream);
        SherpaOnnxDestroyKeywordSpotter(kws);
        remove(keywords_file);
        if (log_file) fclose(log_file);
        return -1;
    }

    printf("\n============================================================\n");
    printf("🎤 紧急监测系统启动...\n");
    printf("============================================================\n");
    printf("采样率: %d Hz\n", sample_rate);
    printf("通道数: %d\n", channels);
    printf("系统正在监听紧急/异常关键词\n");
    printf("按 Ctrl+C 停止监测\n");
    printf("============================================================\n\n");

    // 音频缓冲区
    const int chunk_size = 1600;  // 100ms at 16kHz
    short buffer[chunk_size];
    float samples[chunk_size];

    char last_keyword[256] = "";

    // 主循环
    while (keep_running) {
        // 读取音频数据
        err = snd_pcm_readi(capture_handle, buffer, chunk_size);
        if (err != chunk_size) {
            if (err < 0) {
                fprintf(stderr, "读取音频错误: %s\n", snd_strerror(err));
                snd_pcm_prepare(capture_handle);
            }
            continue;
        }

        // 转换为 float
        for (int i = 0; i < chunk_size; i++) {
            samples[i] = buffer[i] / 32768.0f;
        }

        // 送入检测器
        SherpaOnnxOnlineStreamAcceptWaveform(stream, sample_rate, samples, chunk_size);

        // 检测关键词
        while (SherpaOnnxIsKeywordStreamReady(kws, stream)) {
            SherpaOnnxDecodeKeywordStream(kws, stream);
            const SherpaOnnxKeywordResult *result = SherpaOnnxGetKeywordResult(kws, stream);

            if (result && result->keyword && strlen(result->keyword) > 0) {
                // 避免重复输出
                if (strcmp(result->keyword, last_keyword) != 0) {
                    log_emergency_event(result->keyword);
                    strncpy(last_keyword, result->keyword, sizeof(last_keyword) - 1);
                }

                SherpaOnnxResetKeywordStream(kws, stream);
            }

            SherpaOnnxDestroyKeywordResult(result);
        }
    }

    // 清理资源
    printf("\n正在清理资源...\n");
    snd_pcm_close(capture_handle);
    SherpaOnnxDestroyOnlineStream(stream);
    SherpaOnnxDestroyKeywordSpotter(kws);
    remove(keywords_file);

    if (log_file) {
        fclose(log_file);
    }

    printf("✅ 监测系统已停止\n");
    return 0;
}
