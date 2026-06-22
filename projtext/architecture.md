# C++ AiInterView  - 项目架构文档

## 一、项目概述

本项目是一个基于 AI 的实时语音技术面试平台，支持：
- 实时语音对话（ASR + TTS）
- 简历驱动的智能问题生成
- LLM 智能评分与追问
- 面试报告生成与保存

### 技术架构

```
┌─────────────────────────────────────────────────────────────────┐
│                        应用层 (Application)                       │
│  ┌─────────────┐    ┌──────────────────────────────────────┐    │
│  │  main_qt.cpp │    │           main.cpp (命令行)          │    │
│  │   Qt GUI界面  │    │     CLI + DialogSession 控制台模式    │    │
│  └─────────────┘    └──────────────────────────────────────┘    │
└─────────────────────────────────────────────────────────────────┘
                              │
                              ▼
┌─────────────────────────────────────────────────────────────────┐
│                      面试管理层 (Interview)                       │
│  ┌───────────────────────┐    ┌───────────────────────────────┐  │
│  │   DialogSession       │    │     InterviewSession          │  │
│  │   对话会话控制器       │    │     面试会话管理器             │  │
│  │   - WebSocket通信     │    │     - 问题管理                │  │
│  │   - 音频线程管理       │    │     - 评分与记录              │  │
│  │   - 事件处理          │    │     - 报告生成                │  │
│  └───────────────────────┘    └───────────────────────────────┘  │
└─────────────────────────────────────────────────────────────────┘
                              │
                              ▼
┌─────────────────────────────────────────────────────────────────┐
│                      服务层 (Services)                          │
│  ┌─────────────────┐ ┌───────────────┐ ┌──────────────────┐   │
│  │ RealtimeClient  │ │ AudioManager  │ │   LLMClient      │   │
│  │ WebSocket客户端  │ │ 音频设备管理   │ │ 大语言模型客户端  │   │
│  │ - 连接管理      │ │ - 麦克风录音   │ │ - 问题生成        │   │
│  │ - 协议编解码    │ │ - 扬声器播放   │ │ - 回答评估        │   │
│  └─────────────────┘ └───────────────┘ │ - 总结生成        │   │
│                                        └──────────────────┘   │
│  ┌─────────────────┐                                          │
│  │   PDFParser     │                                          │
│  │  PDF解析器       │                                          │
│  │ - 简历提取       │                                          │
│  └─────────────────┘                                          │
└─────────────────────────────────────────────────────────────────┘
                              │
                              ▼
┌─────────────────────────────────────────────────────────────────┐
│                      公共模块 (Common)                           │
│  ┌──────────┐ ┌──────────┐ ┌──────────┐ ┌──────────────────┐  │
│  │  Config  │ │  Logger  │ │ Protocol  │ │ InterviewState   │  │
│  │ 配置管理  │ │ 日志系统  │ │ 通信协议  │ │ 全局状态机       │  │
│  └──────────┘ └──────────┘ └──────────┘ └──────────────────┘  │
└─────────────────────────────────────────────────────────────────┘
```

---

## 二、模块详解

### 2.1 公共模块 (Common)

#### 2.1.1 Config - 配置管理

**文件**: `include/common/config.h`, `src/common/config.cpp`

**类**: `Config` (单例模式)

**核心功能**:
- 统一管理系统所有配置参数
- 从 JSON 文件加载配置
- 配置验证

**配置结构**:

| 结构体 | 用途 | 关键字段 |
|--------|------|----------|
| `WebSocketConfig` | WebSocket连接配置 | base_url, headers |
| `AudioConfig` | 音频流配置 | sample_rate, channels, chunk |
| `DialogConfig` | 对话AI配置 | bot_name, system_role, speaking_style |
| `TTSConfig` | 语音合成配置 | speaker, sample_rate |
| `ASRConfig` | 语音识别配置 | vad_silence_duration, vad_speech_trigger_duration |
| `LLMConfig` | LLM API配置 | api_url, api_key, model, temperature |

**主要方法**:

| 方法 | 作用 |
|------|------|
| `Instance()` | 获取单例实例 |
| `LoadFromFile(path)` | 从JSON文件加载配置 |
| `GenerateStartSessionRequest()` | 生成StartSession请求的JSON |
| `ValidateConfiguration()` | 验证配置参数有效性 |

---

#### 2.1.2 Logger - 日志系统

**文件**: `include/common/logger.h`, `src/common/logger.cpp`

**类**: `Logger` (单例模式)

**核心功能**:
- 基于 spdlog 的日志封装
- 彩色控制台输出 + 文件持久化
- 支持多级别日志

**日志宏**:

```cpp
LOG_TRACE(...)   // 追踪
LOG_DEBUG(...)   // 调试
LOG_INFO(...)    // 信息
LOG_WARN(...)    // 警告
LOG_ERROR(...)   // 错误
LOG_CRITICAL(...) // 严重错误
```

**初始化**:
```cpp
Logger::Init("interview.log", true);  // debug模式
```

---

#### 2.1.3 Protocol - 通信协议

**文件**: `include/common/protocol.h`, `src/common/protocol.cpp`

**类**: `Protocol` (工具类，所有方法静态)

**核心功能**:
- 二进制协议编解码
- GZIP 压缩/解压
- 大端字节序转换

**协议格式**:
```
[协议头(4字节)] [event(4字节)] [session_id] [payload_size(4字节)] [payload数据]
```

**事件常量** (namespace `events`):

| 事件 | 值 | 方向 | 作用 |
|------|-----|------|------|
| `START_CONNECTION` | 1 | C→S | 开始连接 |
| `FINISH_CONNECTION` | 2 | C→S | 结束连接 |
| `START_SESSION` | 100 | C→S | 开始会话 |
| `FINISH_SESSION` | 102 | C→S | 结束会话 |
| `TASK_REQUEST` | 200 | C→S | 发送音频数据 |
| `CHAT_TEXT_QUERY` | 501 | C→S | 发送文本查询 |
| `CONNECTION_STARTED` | 50 | S→C | 连接已建立 |
| `TTS_START` | 350 | S→C | TTS开始播放 |
| `TTS_END` | 359 | S→C | TTS播放结束 |
| `USER_START_SPEAKING` | 450 | S→C | 用户开始说话 |
| `ASR_RESULT` | 451 | S→C | 语音识别结果 |
| `USER_STOP_SPEAKING` | 459 | S→C | 用户停止说话 |

**主要方法**:

| 方法 | 作用 |
|------|------|
| `GenerateHeader()` | 生成协议头 |
| `ParseResponse()` | 解析服务器响应 |
| `BuildFullRequest()` | 构建完整请求 |
| `BuildClientAudioRequest()` | 构建音频请求 |
| `CompressGzip()` | GZIP压缩 |
| `DecompressGzip()` | GZIP解压 |

---

#### 2.1.4 InterviewStateMachine - 全局状态机

**文件**: `include/common/interview_state.h`, `src/common/interview_state.cpp`

**类**: `InterviewStateMachine` (单例模式)

**状态枚举** (`InterviewState`):

| 状态 | 含义 |
|------|------|
| `kConnecting` | 连接服务器中 |
| `kInterviewerSpeaking` | 面试官说话中 (TTS) |
| `kIdle` | 空闲/等待候选人说话 |
| `kCandidateSpeaking` | 候选人说话中 (录音) |
| `kInterviewerThinking` | 面试官思考/评估中 |
| `kSessionEnding` | 会话结束中 |
| `kCompleted` | 会话完成 |
| `kError` | 错误/异常 |

**状态转换图**:
```
                    ┌──────────────┐
                    │  kConnecting │ ←─── Connect()
                    └──────┬───────┘
                           │ CONNECTION_STARTED
                           ▼
┌───────────────────────────────────────────────────────────────┐
│                    kInterviewerSpeaking                       │
│                    (开场白/提问 TTS播放)                        │
└─────────────────────────────┬─────────────────────────────────┘
                              │ TTS_END + 音频队列空
                              ▼
                    ┌─────────────────┐
                    │     kIdle      │
                    │ (等待候选人说话) │
                    └────────┬────────┘
                             │
        ┌────────────────────┼────────────────────┐
        │                    │                    │
        │ USER_START         │                    │ USER_START
        │ SPEAKING           │                    │ SPEAKING
        ▼                    │                    ▼
┌───────────────────┐        │         ┌────────────────────┐
│ kCandidateSpeaking │        │         │ (如果面试官正在说话) │
│  (候选人回答中)     │        │         │   忽略事件           │
└─────────┬─────────┘        │         └────────────────────┘
          │                    │
          │ USER_STOP          │ ASR_RESULT
          │ SPEAKING            │ (is_final=true)
          │ + ASR_RESULT        │
          ▼                    ▼
┌───────────────────┐  ┌──────────────────────┐
│kInterviewerThinking│  │ 处理临时结果          │
│  (评估回答/追问)    │  │ (不更新状态)          │
└─────────┬─────────┘  └──────────────────────┘
          │
          ├──────────────────────────────────┐
          │                                  │
          │ ShouldFollowUp?                  │ IsComplete?
          ▼                                  ▼
┌──────────────────────┐         ┌──────────────────────┐
│ kInterviewerSpeaking │         │  发送总结 → kIdle     │
│ (追问问题)           │         │  延迟Stop()          │
└──────────────────────┘         └──────────────────────┘
```

**主要方法**:

| 方法 | 作用 |
|------|------|
| `Instance()` | 获取单例实例 |
| `GetState()` | 获取当前状态 (线程安全) |
| `SetState()` | 设置新状态 (触发回调) |
| `SetStateChangeCallback()` | 注册状态变化回调 |
| `GetStateName()` | 获取状态中文名称 |

---

### 2.2 服务层 (Services)

#### 2.2.1 RealtimeClient - WebSocket客户端

**文件**: `include/services/realtime_client.h`, `src/services/realtime_client.cpp`

**类**: `RealtimeClient` (Pimpl模式)

**核心功能**:
- 与字节跳动实时对话服务建立WebSocket连接
- 发送音频数据 (TASK_REQUEST)
- 发送文本查询 (CHAT_TEXT_QUERY)
- 接收并解析服务器响应

**依赖技术**:
- Boost.Asio (网络异步IO)
- Boost.Beast (WebSocket)
- OpenSSL (TLS加密)

**主要方法**:

| 方法 | 作用 |
|------|------|
| `Connect()` | 连接服务器 (自动完成START_CONNECTION和START_SESSION) |
| `SendAudioData(audio)` | 发送麦克风录音 |
| `SendTextQuery(text)` | 发送文本让AI说话 |
| `ReceiveResponse()` | 接收服务器响应 (阻塞) |
| `SetResponseCallback()` | 设置事件回调 |
| `Close()` | 关闭连接 |

**内部流程** (Connect):
```
1. DNS解析
2. TCP连接 + SSL握手
3. WebSocket握手 (添加认证头)
4. 发送START_CONNECTION
5. 接收CONNECTION_STARTED
6. 生成session_id
7. 发送START_SESSION (包含ASR/TTS/Dialog配置)
8. 启动接收线程
```

**回调事件处理**:
```cpp
SetResponseCallback([](const ParsedResponse& resp) {
    if (resp.event == events::TTS_START) { /* TTS开始 */ }
    if (resp.event == events::TTS_END) { /* TTS结束 */ }
    if (resp.event == events::USER_START_SPEAKING) { /* 用户开始说话 */ }
    if (resp.event == events::ASR_RESULT) { /* 识别结果 */ }
    if (resp.event == events::USER_STOP_SPEAKING) { /* 用户停止说话 */ }
    if (resp.message_type == "SERVER_ACK" && has_audio) { /* TTS音频数据 */ }
});
```

---

#### 2.2.2 AudioDeviceManager - 音频设备管理

**文件**: `include/services/audio_manager.h`, `src/services/audio_manager.cpp`

**类**: `AudioDeviceManager` (Pimpl模式)

**核心功能**:
- 封装 PortAudio 库
- 麦克风录音 (输入)
- 扬声器播放 (输出)

**音频配置**:

| 配置项 | 输入 (麦克风) | 输出 (扬声器) |
|--------|---------------|---------------|
| 采样率 | 16000 Hz | 24000 Hz |
| 声道数 | 1 (单声道) | 1 (单声道) |
| 格式 | paInt16 (16位PCM) | paFloat32 (32位浮点) |
| 缓冲区 | 3200帧 | 4800帧 |
| 延迟 | ~200ms | ~200ms |

**主要方法**:

| 方法 | 作用 |
|------|------|
| `OpenInputStream()` | 打开麦克风输入流 |
| `OpenOutputStream()` | 打开扬声器输出流 |
| `ReadAudio()` | 读取麦克风数据 (阻塞, 返回int16数组) |
| `WriteAudio(audio)` | 播放音频 (阻塞, 输入float数组) |
| `Cleanup()` | 关闭流并终止PortAudio |

**使用示例**:
```cpp
// 麦克风线程
std::vector<int16_t> audio = manager.ReadAudio();  // 阻塞200ms
client.SendAudioData(audio_bytes);

// 播放线程
manager.WriteAudio(float_audio);  // 阻塞播放
```

---

#### 2.2.3 LLMClient - 大语言模型客户端

**文件**: `include/services/llm_client.h`, `src/services/llm_client.cpp`

**类**: `LLMClient` (Pimpl模式)

**核心功能**:
- 与LLM API交互 (OpenAI兼容格式)
- 根据简历生成面试问题
- 评估候选人回答
- 生成面试总结

**依赖技术**:
- libcurl (HTTP请求)
- nlohmann/json (JSON解析)

**主要方法**:

| 方法 | 作用 | 返回格式 |
|------|------|----------|
| `SendMessage(msg, system)` | 发送单条消息 | string |
| `SendConversation(msgs)` | 多轮对话 | string |
| `GenerateQuestionsFromResume(text, n)` | 从简历生成问题 | JSON数组 |
| `EvaluateAnswer(question, answer)` | 评估回答 | JSON对象 |
| `GenerateSummary(records, resume)` | 生成面试总结 | JSON对象 |

**GenerateQuestionsFromResume 返回格式**:
```json
[
  {
    "question": "在你的XX项目中，如何管理内存？",
    "category": "内存管理",
    "level": "intermediate",
    "key_points": ["智能指针", "RAII"],
    "expected_keywords": ["shared_ptr", "unique_ptr"]
  }
]
```

**EvaluateAnswer 返回格式**:
```json
{
  "score": 75,
  "feedback": "理解基本概念，但对底层实现掌握不够",
  "need_followup": true,
  "followup_question": "能详细说明shared_ptr的引用计数实现吗？",
  "strengths": ["理解了智能指针的基本用法"],
  "weaknesses": ["未提及线程安全问题"]
}
```

**GenerateSummary 返回格式**:
```json
{
  "overall_score": 75,
  "summary": "候选人具备扎实的C++基础...",
  "strengths": ["内存管理理解深入", "熟悉STL容器"],
  "weaknesses": ["多线程经验不足"],
  "suggestions": ["系统学习C++11/14/17新特性"],
  "recommendation": "推荐",
  "hiring_level": "中级C++工程师"
}
```

---

#### 2.2.4 PDFParser - PDF解析器

**文件**: `include/services/pdf_parser.h`, `src/services/pdf_parser.cpp`

**类**: `PDFParser` (Pimpl模式)

**核心功能**:
- 使用 PoDoFo 库解析PDF文件
- 提取简历文本内容

**主要方法**:

| 方法 | 作用 |
|------|------|
| `ExtractText(path)` | 从PDF提取所有文本 |
| `IsValidPDF(path)` | 检查PDF是否有效 |

---

### 2.3 面试管理层 (Interview)

#### 2.3.1 DialogSession - 对话会话控制器

**文件**: `include/interview/dialog_session.h`, `src/interview/dialog_session.cpp`

**类**: `DialogSession` (Pimpl模式)

**核心功能**:
- 协调音频流和WebSocket通信
- 管理面试流程状态
- 处理服务器事件
- 控制问题切换和追问

**内部组件**:
- `AudioDeviceManager` - 音频设备管理
- `RealtimeClient` - WebSocket客户端
- `InterviewSession` - 面试会话管理

**线程模型**:
```
主线程 (Start/Stop由外部调用)
    │
    ├─ 麦克风线程 (MicrophoneThreadFunc)
    │   └─ 循环读取麦克风 → 发送到服务器
    │
    ├─ 播放线程 (PlaybackThreadFunc)
    │   └─ 循环从队列取音频 → 播放到扬声器
    │
    └─ 接收线程 (在RealtimeClient内部)
        └─ 循环接收响应 → HandleServerResponse
```

**主要方法**:

| 方法 | 作用 |
|------|------|
| `ConfigureResumeInterview(path, n)` | 配置简历驱动面试 |
| `ConfigureDefaultInterview(n)` | 配置默认面试 |
| `Start()` | 启动会话 (连接+音频线程) |
| `Stop()` | 停止会话 (保存报告) |
| `IsRunning()` | 检查是否运行中 |
| `SetDialogContentCallback()` | 设置对话内容回调 |

**事件处理流程** (HandleEvent):
```
1. TTS_START → 面试官开始说话
   - is_playing_audio = true
   - 更新状态为 kInterviewerSpeaking

2. TTS_END → 面试官说完一句话
   - tts_cnt-- (计数器减1)
   - 不立即切换状态，等待音频队列清空

3. USER_START_SPEAKING → 检测到用户说话
   - 如果正在播放TTS → 忽略
   - 否则 → 更新状态为 kCandidateSpeaking
   - 清空播放队列

4. ASR_RESULT (is_final=true) → 识别到完整句子
   - 保存到 pending_answer
   - 更新状态为 kInterviewerThinking
   - ProcessPendingAnswer()

5. USER_STOP_SPEAKING → 用户停止说话
   - 更新状态为 kInterviewerThinking
   - ProcessPendingAnswer()
```

**ProcessPendingAnswer 流程**:
```
1. 检查开场白是否完成
   └─ 未完成 → 发送第一道问题

2. 记录回答 → InterviewSession.RecordAnswer()
   └─ LLM评分 + 判断是否追问

3. 判断下一步
   ├─ 需要追问 → 发送追问问题
   ├─ 还有问题 → 发送下一题
   └─ 全部完成 → 发送总结 → 延迟Stop()
```

---

#### 2.3.2 InterviewSession - 面试会话管理器

**文件**: `include/interview/interview_manager.h`, `src/interview/interview_manager.cpp`

**类**: `InterviewSession` (Pimpl模式)

**核心功能**:
- 面试问题管理
- 候选人回答记录与评分
- 面试报告生成

**主要方法**:

| 方法 | 作用 |
|------|------|
| `GenerateDefaultQuestions(n)` | 生成默认C++面试题 |
| `LoadQuestionsFromResume(path, n)` | 从PDF简历加载问题 |
| `GetIntroPrompt()` | 获取开场白提示词 |
| `GetFirstQuestion()` | 获取第一道题 |
| `GetNextQuestion()` | 获取下一道题 |
| `GetFollowUpQuestion()` | 获取追问问题 |
| `RecordAnswer(answer)` | 记录回答并评分 |
| `ShouldFollowUp()` | 判断是否需要追问 |
| `IsComplete()` | 检查面试是否完成 |
| `GenerateSummary()` | 生成面试总结 |
| `GenerateReport()` | 生成JSON报告 |
| `SaveReport()` | 保存报告到文件 |

**报告JSON结构**:
```json
{
  "candidate_name": "张三",
  "interview_date": "2025-01-15 10:30:00",
  "duration_minutes": 45.5,
  "total_questions": 15,
  "average_score": 72.5,
  "total_score": 1087,
  "records": [
    {
      "question": "请说说智能指针的作用",
      "category": "内存管理",
      "level": "intermediate",
      "answer": "智能指针用于自动管理内存...",
      "timestamp": "10:32:15",
      "score": 75,
      "feedback": "理解基本概念，细节不够深入"
    }
  ],
  "evaluation": "良好 - C++基础扎实，推荐录用",
  "summary_text": "本次面试..."
}
```

---

### 2.4 用户界面层 (UI)

#### 2.4.1 MainWindow - 主窗口

**文件**: `include/ui/mainwindow.h`, `src/ui/mainwindow.cpp`

**类**: `MainWindow : public QMainWindow`

**核心功能**:
- Qt GUI 主窗口
- 显示面试状态和对话内容
- 注册全局状态机回调，实时更新UI

**UI组件**:
- 菜单栏 (文件、帮助)
- 工具栏 (新建会话、开始面试按钮)
- 状态标签 (显示当前状态)
- 消息显示区 (QTextEdit)
- 进度条 (显示面试进度)
- 状态栏 (Qt StatusBar)

**主要方法**:

| 方法 | 作用 |
|------|------|
| `SetupUi()` | 初始化UI组件 |
| `OnNewSession()` | 新建会话 (弹出配置对话框) |
| `OnStartSession()` | 开始面试 (启动会话线程) |
| `OnStateChangedFromMachine()` | 状态机回调触发的UI更新 |
| `UpdateUIState()` | 根据状态更新UI |
| `AppendMessage()` | 添加消息到显示区 |

**状态机回调集成**:
```cpp
// 构造函数中注册
InterviewStateMachine::Instance().SetStateChangeCallback(
    [this](old_state, new_state) {
        QMetaObject::invokeMethod(this, [this, new_state]() {
            OnStateChangedFromMachine(new_state);
        }, Qt::QueuedConnection);
    }
);
```

---

#### 2.4.2 ConfigDialog - 配置对话框

**文件**: `include/ui/config_dialog.h`, `src/ui/config_dialog.cpp`

**类**: `ConfigDialog : public QDialog`

**核心功能**:
- 新建会话时的参数配置
- 候选人姓名输入
- 简历文件选择
- 问题数量设置

**组件**:
- 候选人信息组
- 简历设置组 (可选)
- 问题设置组

---

## 三、模块交互流程

### 3.1 程序启动流程

#### Qt GUI 模式 (main_qt.cpp)

```
main()
  │
  ├─ QApplication 初始化
  │
  ├─ Logger::Init() - 初始化日志
  │
  ├─ Config::Instance().LoadFromFile() - 加载配置
  │
  ├─ MainWindow window - 创建主窗口
  │
  ├─ window.show() - 显示窗口
  │
  └─ app.exec() - 进入Qt事件循环
       │
       ├─ 用户点击"新建会话"
       │   └─ ConfigDialog 配置 → OnNewSession()
       │
       └─ 用户点击"开始面试"
            └─ OnStartSession()
                 │
                 ├─ 创建 DialogSession
                 ├─ 设置对话回调
                 ├─ ConfigureResumeInterview / ConfigureDefaultInterview
                 └─ Start() → 启动会话
```

#### 命令行模式 (main.cpp)

```
main()
  │
  ├─ CLI11 解析命令行参数
  │
  ├─ Config::Instance().LoadFromFile()
  │
  ├─ Logger::Init()
  │
  ├─ CLI::App 解析 (--config, --candidate, --resume等)
  │
  ├─ DialogSession session(candidate_name)
  │
  ├─ session.ConfigureResumeInterview() [可选]
  │
  ├─ 注册信号处理器 (Ctrl+C)
  │
  ├─ session.Start()
  │
  ├─ while(session.IsRunning()) 轮询
  │
  └─ session.Stop() → 保存报告
```

---

### 3.2 面试对话流程

```
┌─────────────┐
│   候选人    │
└──────┬──────┘
       │
       │ 1. 麦克风录音 (16kHz PCM)
       ▼
┌─────────────┐     ┌─────────────┐
│AudioManager │────▶│RealtimeClient│
│ (麦克风线程) │     │ (发送音频)   │
└─────────────┘     └──────┬──────┘
                           │
                           │ WebSocket
                           ▼
                    ┌───────────────┐
                    │ 火山引擎服务器  │
                    │   ASR + TTS   │
                    └───────┬───────┘
                            │
          ┌─────────────────┼─────────────────┐
          │                 │                 │
          │ 2a. 识别结果     │ 2b. TTS音频     │ 2c. 事件
          │    (ASR_RESULT) │    (SERVER_ACK) │    (TTS_START等)
          ▼                 ▼                 ▼
┌─────────────────┐  ┌───────────┐  ┌─────────────────┐
│ DialogSession   │  │ 播放队列   │  │ DialogSession   │
│ HandleEvent()   │  │           │  │ HandleEvent()   │
└────────┬────────┘  └─────┬─────┘  └────────┬────────┘
         │                  │                 │
         │ ProcessPending   │ PlaybackThread  │
         │ Answer()         │ Func()          │
         ▼                  ▼                 │
┌─────────────────┐  ┌───────────┐            │
│InterviewSession │  │AudioManager│            │
│ RecordAnswer()  │  │ (播放音频) │            │
│ LLM评分         │  └───────────┘            │
└────────┬────────┘           │                 │
         │                    │                 │
         │ 3. 获取下一题/追问   │ 4. 播放TTS      │
         │ SendNextPrompt()    │ 扬声器          │
         ▼                    ▼                 │
┌─────────────────┐  ┌───────────┐            │
│ RealtimeClient  │  │   候选人   │◀────────────┘
│ SendTextQuery() │  │ (听到问题) │
└────────┬────────┘  └───────────┘
         │
         │ WebSocket
         ▼
  ┌─────────────┐
  │ 火山引擎服务器 │
  │ TTS合成语音  │
  └─────────────┘
```

---

### 3.3 完整面试流程时序

```
时间轴        候选人          DialogSession           InterviewSession         RealtimeClient
  │
  │             │                    │                         │                      │
  ├─────────────┼────────────────────┼─────────────────────────┼──────────────────────┤
  │             │                    │                         │                      │
  │  Start()    │                    │                         │                      │
  │────────────▶│                    │                         │                      │
  │             │                    │                         │                      │
  │             │ Connect()          │                         │                      │
  │─────────────┼────────────────────┼─────────────────────────┼──────────────────────▶│
  │             │                    │                         │                      │ Connect
  │             │                    │                         │                      │ (WebSocket)
  │             │                    │                         │                      │
  │             │ OpenStreams()      │                         │                      │
  │─────────────┼────────────────────┼─────────────────────────┼──────────────────────┤
  │             │                    │                         │                      │
  │             │ StartThreads()     │                         │                      │
  │─────────────┼────────────────────┼─────────────────────────┼──────────────────────┤
  │             │                    │                         │                      │
  │             │                    │ GetIntroPrompt()        │                      │
  │             │                    │────────────────────────▶│                      │
  │             │                    │                         │                      │
  │             │                    │                         │ GetFirstQuestion()   │
  │             │                    │                         │─────────────────────▶│
  │             │                    │                         │                      │
  │             │ SendTextQuery()    │                         │                      │
  │─────────────┼────────────────────┼─────────────────────────┼──────────────────────▶│
  │             │                    │                         │                      │ SendQuery
  │             │                    │                         │                      │
  ├─────────────┼────────────────────┼─────────────────────────┼──────────────────────┤
  │             │                    │                         │                      │
  │             │◀─────────TTS_START─│─TTS_START───────────────│──────────────────────│
  │             │                    │                         │                      │
  │             │◀───────────────────│─SERVER_ACK (音频)────────│──────────────────────│
  │             │                    │                         │                      │
  │             │                    │ kInterviewerSpeaking     │                      │
  │             │                    │                         │                      │
  │ (听到问题)   │                    │                         │                      │
  │             │                    │                         │                      │
  │             │◀─────────TTS_END───│─TTS_END──────────────────│──────────────────────│
  │             │                    │                         │                      │
  │             │                    │ kIdle (等待回答)         │                      │
  │             │                    │                         │                      │
  ├─────────────┼────────────────────┼─────────────────────────┼──────────────────────┤
  │             │                    │                         │                      │
  │ 开始说话     │                    │                         │                      │
  │────────────▶│                    │                         │                      │
  │             │◀──USER_START───────│─USER_START_SPEAKING─────│──────────────────────│
  │             │                    │                         │                      │
  │             │                    │ kCandidateSpeaking      │                      │
  │             │                    │                         │                      │
  │             │                    │ (麦克风发送录音)          │                      │
  │─────────────┼────────────────────┼─────────────────────────┼──────────────────────▶│
  │             │                    │                         │                      │ SendAudio
  │             │                    │                         │                      │
  │             │                    │◀───ASR_RESULT───────────│──────────────────────│
  │             │                    │  (临时结果)              │                      │
  │             │                    │                         │                      │
  │ 停止说话     │                    │                         │                      │
  │────────────▶│                    │                         │                      │
  │             │◀──USER_STOP────────│─USER_STOP_SPEAKING──────│──────────────────────│
  │             │                    │                         │                      │
  │             │                    │◀───ASR_RESULT───────────│──────────────────────│
  │             │                    │  (最终结果)              │                      │
  │             │                    │                         │                      │
  │             │                    │ ProcessPendingAnswer()   │                      │
  │             │                    │────────────────────────▶│                      │
  │             │                    │                         │                      │
  │             │                    │                         │ RecordAnswer()       │
  │             │                    │                         │ LLM评分              │
  │             │                    │                         │─────────────────────▶│
  │             │                    │                         │                      │ LLM API
  │             │                    │                         │                      │
  │             │                    │ kInterviewerThinking     │                      │
  │             │                    │                         │                      │
  │             │                    │ ShouldFollowUp?          │                      │
  │             │                    │                         │                      │
  │             │                    │ ├─ Yes: GetFollowUp()   │                      │
  │             │                    │ └─ No: GetNextQuestion()│                      │
  │             │                    │                         │                      │
  │             │                    │ SendNextPrompt()        │                      │
  │─────────────┼────────────────────┼─────────────────────────┼──────────────────────▶│
  │             │                    │                         │                      │
  │ (下一题/追问) │                    │                         │                      │
  │             │                    │                         │                      │
  │  重复上述流程... │                 │                         │                      │
  │             │                    │                         │                      │
  ├─────────────┼────────────────────┼─────────────────────────┼──────────────────────┤
  │             │                    │                         │                      │
  │             │                    │ IsComplete?             │                      │
  │             │                    │────────────────────────▶│                      │
  │             │                    │                         │                      │
  │             │                    │ GenerateSummary()       │                      │
  │             │                    │────────────────────────▶│                      │
  │             │                    │                         │                      │
  │             │                    │                         │ GenerateSummary()    │
  │             │                    │                         │─────────────────────▶│
  │             │                    │                         │                      │ LLM API
  │             │                    │                         │                      │
  │             │                    │ SendNextPrompt(总结)     │                      │
  │─────────────┼────────────────────┼─────────────────────────┼──────────────────────▶│
  │             │                    │                         │                      │
  │ (听到总结)   │                    │                         │                      │
  │             │                    │                         │                      │
  │             │                    │ 延迟5秒 → Stop()        │                      │
  │             │                    │                         │                      │
  │             │                    │ SaveReport()           │                      │
  │             │                    │────────────────────────▶│                      │
  │             │                    │                         │                      │
  │             │                    │ kCompleted              │                      │
  │             │                    │                         │                      │
  └─────────────┴────────────────────┴─────────────────────────┴──────────────────────┘
```

---

## 四、配置文件格式

**文件**: `config/default_config.json`

```json
{
  // 音频配置
  "audio": {
    "input": {           // 麦克风配置
      "chunk": 3200,     // 缓冲区帧数
      "channels": 1,      // 单声道
      "sample_rate": 16000,  // 16kHz采样率
      "bit_size": 16,     // 16位PCM
      "format": "pcm"
    },
    "output": {          // 扬声器配置
      "chunk": 4800,
      "channels": 1,
      "sample_rate": 24000,  // 24kHz (匹配TTS)
      "bit_size": 16,
      "format": "pcm"
    }
  },

  // WebSocket配置
  "ws": {
    "base_url": "wss://openspeech.bytedance.com/api/v3/realtime/dialogue",
    "headers": {
      "X-Api-App-ID": "...",
      "X-Api-Access-Key": "...",
      "X-Api-Resource-Id": "volc.speech.dialog",
      "X-Api-App-Key": "...",
      "X-Api-Connect-Id": ""  // 空字符串会自动生成UUID
    }
  },

  // 对话AI配置
  "dialog": {
    "bot_name": "希加加面试官",
    "system_role": "你是一位C++技术面试官...",  // 系统提示词
    "speaking_style": "简洁直接，每次发言控制在三句...",  // 说话风格
    "city": "北京",
    "strict_audit": false,
    "audit_response": "...",
    "recv_timeout": 10,
    "input_mod": "audio"
  },

  // TTS配置
  "tts": {
    "speaker": "zh_male_yunzhou_jupiter_bigtts",  // 中文男声
    "channel": 1,
    "format": "pcm",
    "sample_rate": 24000  // 必须与output.sample_rate一致
  },

  // ASR配置 (VAD参数)
  "asr": {
    "end_smooth_window_ms": 2000,      // 结束平滑窗口
    "vad_silence_duration": 2500,       // 静音触发结束(毫秒)
    "vad_speech_trigger_duration": 400  // 语音触发开始(毫秒)
  },

  // LLM配置
  "llm": {
    "api_url": "https://api.tokenpony.cn/v1/chat/completions",
    "api_key": "...",
    "model": "qwen3-8b",
    "temperature": 0.3,
    "max_tokens": 32000,
    "timeout_seconds": 60
  }
}
```

---

## 五、依赖库

| 库 | 用途 | 版本 |
|-----|------|------|
| **Qt6/Qt5** | GUI框架 | 6.x / 5.x |
| **Boost** | 网络/WebSocket/线程 | 1.79+ |
| **OpenSSL** | TLS加密 | 1.1+ |
| **PortAudio** | 跨平台音频 | - |
| **libcurl** | HTTP客户端 | - |
| **PoDoFo** | PDF解析 | - |
| **spdlog** | 日志库 | - |
| **nlohmann/json** | JSON解析 | 3.x |
| **zlib** | GZIP压缩 | - |
| **CLI11** | 命令行解析 | - |

---

## 六、编译与运行

### 编译 (CMake)

```bash
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . --config Release
```

### 运行

**Qt GUI 模式**:
```bash
./CppInterviewSystem
```

**命令行模式**:
```bash
./CppInterviewSystem --config-file config/default_config.json \
                      --candidate "张三" \
                      --resume resume.pdf \
                      --questions 20 \
                      --debug
```

---

## 七、扩展建议

1. **支持多轮追问**: 当前最多1轮追问，可扩展为多轮
2. **自定义评分标准**: 支持配置文件定义评分规则
3. **面试官角色定制**: 支持多种面试官风格
4. **录音回放**: 支持面试录音导出
5. **并发面试**: 支持同时进行多场面试
6. **报告模板**: 支持自定义报告格式
