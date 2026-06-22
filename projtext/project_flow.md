# AiInterview 项目流程文档

## 1. 系统架构

```mermaid
graph TB
    subgraph UI层
        MW[MainWindow]
        OV[Observer Pattern]
    end
    
    subgraph Interview层
        IM[InterviewManager]
        DS[DialogSession]
    end
    
    subgraph Service层
        RC[RealtimeClient]
        AM[AudioManager]
    end
    
    subgraph Common层
        SM[InterviewStateMachine]
        CFG[Config Singleton]
        PROT[Protocol]
    end
    
    UI层 --> Interview层
    OV --> Interview层
    Interview层 --> Service层
    Service层 --> Common层
    
    subgraph 外部服务
        WS[WebSocket Server<br/>wss://openspeech.bytedance.com]
        LLM[LLM Service]
        ASR[ASR Service]
        TTS[TTS Service]
    end
    
    RC --> WS
    AM --> WS
```

## 2. 目录结构

```
AiInterview/
├── CMakeLists.txt              # 构建配置
├── vcpkg.json                   # 依赖管理
├── config/                      # 配置文件
│   └── config.json
├── include/                     # 头文件
│   ├── common/                  # 公共模块
│   │   ├── config.h             # 配置单例
│   │   ├── interview_state.h    # 状态机
│   │   └── protocol.h           # 协议编解码
│   ├── services/                # 服务模块
│   │   ├── realtime_client.h    # WebSocket客户端
│   │   └── audio_manager.h      # 音频管理
│   ├── interview/               # 面试业务
│   │   ├── interview_manager.h  # 面试管理
│   │   └── dialog_session.h     # 对话会话
│   └── ui/                      # UI模块
│       └── mainwindow.h         # 主窗口
├── src/                         # 源文件
│   ├── main_qt.cpp
│   ├── common/
│   ├── services/
│   ├── interview/
│   └── ui/
└── out/                         # 输出目录
```

## 3. 核心模块说明

### 3.1 Common层

| 模块 | 文件 | 说明 |
|------|------|------|
| Config | `config.h` | 单例模式，管理所有配置（WebSocket、音频、LLM等） |
| InterviewStateMachine | `interview_state.h` | 状态机单例，管理面试状态转换 |
| Protocol | `protocol.h` | 二进制协议编解码，支持GZIP压缩 |

### 3.2 Service层

| 模块 | 文件 | 说明 |
|------|------|------|
| RealtimeClient | `realtime_client.h` | WebSocket客户端，连接字节跳动实时对话服务 |
| AudioManager | `audio_manager.h` | 音频设备管理（PortAudio封装） |

### 3.3 Interview层

| 模块 | 文件 | 说明 |
|------|------|------|
| InterviewManager | `interview_manager.h` | 面试会话管理（Pimpl模式） |
| DialogSession | `dialog_session.h` | 对话会话协调（Pimpl+观察者模式） |

### 3.4 UI层

| 模块 | 文件 | 说明 |
|------|------|------|
| MainWindow | `mainwindow.h` | Qt主窗口 |

## 4. 面试流程图

```mermaid
flowchart TD
    A[启动程序] --> B[加载配置]
    B --> C[初始化状态机]
    C --> D[用户上传简历]
    D --> E[启动面试]
    E --> F[kConnecting<br/>连接WebSocket]
    
    F --> G{连接成功?}
    G -->|是| H[kInterviewerSpeaking<br/>面试官开始说话]
    G -->|否| I[kError<br/>显示错误]
    
    H --> J[播放面试官语音]
    J --> K[kIdle<br/>等待用户输入]
    
    K --> L{检测到用户开始说话?}
    L -->|是| M[kCandidateSpeaking<br/>用户正在说话]
    L -->|超时| N[kInterviewerThinking<br/>面试官思考]
    
    M --> O[采集用户音频]
    O --> P[实时发送到ASR]
    P --> Q{用户停止说话?}
    Q -->|否| O
    Q -->|是| N
    
    N --> R[调用LLM生成回答]
    R --> S[调用LLM生成下一个问题]
    S --> T[生成面试报告]
    
    T --> U{还有问题?}
    U -->|是| H
    U -->|否| V[kSessionEnding<br/>结束会话]
    
    V --> W[kCompleted<br/>面试完成]
    W --> X[显示报告]
    
    I --> Y[清理资源]
    X --> Y
```

## 5. 状态机转换

```mermaid
stateDiagram-v2
    [*] --> kConnecting
    kConnecting --> kInterviewerSpeaking: 连接成功
    kConnecting --> kError: 连接失败
    
    kInterviewerSpeaking --> kIdle: 播放完成
    
    kIdle --> kCandidateSpeaking: 检测到用户说话
    kIdle --> kInterviewerThinking: 超时无输入
    
    kCandidateSpeaking --> kCandidateSpeaking: 持续说话
    kCandidateSpeaking --> kInterviewerThinking: 用户停止
    
    kInterviewerThinking --> kInterviewerSpeaking: 生成回答
    kInterviewerThinking --> kSessionEnding: 面试结束
    
    kSessionEnding --> kCompleted: 完成
    kSessionEnding --> kError: 发生错误
    kError --> [*]
    kCompleted --> [*]
```

## 6. WebSocket通信时序

```mermaid
sequenceDiagram
    participant UI as MainWindow
    participant DS as DialogSession
    participant RC as RealtimeClient
    participant WS as ByteDance Server
    participant AM as AudioManager
    
    UI->>DS: 启动面试
    DS->>RC: 建立连接
    RC->>WS: WSS握手
    WS-->>RC: 连接成功
    
    loop 面试循环
        DS->>AM: 播放问题音频
        AM-->>DS: 播放完成
        DS->>AM: 开始录音
        AM->>RC: 音频数据
        RC->>WS: 发送音频帧
        WS-->>RC: 识别结果/响应
        
        alt 面试官回答
            RC-->>DS: 音频数据
            DS->>AM: 播放音频
        else 用户需要回答
            RC-->>DS: 文本问题
            DS->>DS: 调用LLM生成答案
        end
    end
    
    DS->>RC: 关闭连接
    RC->>WS: 断开连接
    DS->>UI: 面试完成
```

## 7. 音频处理流程

```mermaid
flowchart LR
    subgraph 输入
        subgraph 麦克风采集
            M[麦克风] --> PA[PortAudio]
        end
    end
    
    PA --> |16kHz/16bit PCM| PRE[预处理]
    PRE --> |音频帧| ASR[ASR识别]
    ASR --> |文本| LLM[LLM处理]
    
    subgraph 输出
        subgraph 扬声器播放
            DA[数模转换] --> SPK[扬声器]
        end
    end
    
    LLM --> |文本| TTS[TTS合成]
    TTS --> |24kHz/float32| DA
    
    subgraph 编解码
        GZ[GZIP压缩] --> PROTO[Protocol]
        PROTO --> WS[WebSocket]
        WS --> PROTO
    end
```

**音频参数：**
- 输入：16000Hz，16bit，单声道
- 输出：24000Hz，float32
- 块大小：200ms

## 8. LLM集成流程

```mermaid
flowchart TD
    A[获取面试问题] --> B[调用LLM API]
    B --> C{调用类型}
    
    C -->|问题生成| D[generateQuestion]
    C -->|回答生成| E[generateAnswer]
    C -->|评分| F[scoreAnswer]
    C -->|报告生成| G[generateReport]
    
    D --> H[解析JSON响应]
    E --> H
    F --> H
    G --> H
    
    H --> I{解析成功?}
    I -->|是| J[返回结果]
    I -->|否| K[返回错误]
    
    subgraph Prompt工程
        Q1[技术问题Prompt]
        Q2[行为问题Prompt]
        Q3[评分标准Prompt]
    end
```

## 9. 程序启动流程

```mermaid
flowchart TD
    A[main_qt.cpp] --> B[QApplication构造]
    B --> C[Config::instance初始化]
    C --> D[加载config.json]
    D --> E[InterviewManager构造]
    E --> F[DialogSession构造]
    F --> G[RealtimeClient构造]
    G --> H[AudioManager初始化]
    H --> I[MainWindow构造]
    I --> J[show窗口]
    J --> K[exec事件循环]
```

## 10. 依赖关系

| 依赖库 | 版本 | 用途 |
|--------|------|------|
| Qt6/Qt5 | - | GUI框架 |
| OpenSSL | - | SSL/TLS加密 |
| Boost | 1.79+ | 核心库 |
| nlohmann_json | - | JSON解析 |
| ZLIB | - | GZIP压缩 |
| PortAudio | - | 音频采集播放 |
| CURL | - | HTTP请求 |
| podofo | - | PDF简历解析 |
| spdlog | - | 日志库 |

## 11. 配置文件结构

```json
{
  "websocket": {
    "url": "wss://openspeech.bytedance.com",
    "appid": "",
    "token": ""
  },
  "audio": {
    "input_sample_rate": 16000,
    "output_sample_rate": 24000,
    "input_channels": 1,
    "output_channels": 1,
    "input_bit_depth": 16,
    "output_bit_depth": 32,
    "chunk_duration_ms": 200
  },
  "dialog": {
    "question_count": 5,
    "timeout_seconds": 60,
    "enable_vad": true
  },
  "tts": {
    "voice": "apiangemini"
  },
  "asr": {
    "model": "fasrapi"
  },
  "llm": {
    "provider": "doubao",
    "api_url": "",
    "api_key": ""
  }
}
```

## 12. 关键设计模式

1. **单例模式 (Singleton)**
   - `Config`: 全局配置管理
   - `InterviewStateMachine`: 全局状态管理

2. **Pimpl模式 (Pointer to Implementation)**
   - `DialogSession`: 隐藏实现细节
   - `InterviewManager`: 隐藏实现细节

3. **观察者模式 (Observer)**
   - `DialogSession`: 通知UI状态变化

4. **状态机模式 (State Machine)**
   - `InterviewStateMachine`: 管理面试状态流转

5. **工厂模式 (Factory)**
   - 配置创建各种服务实例
