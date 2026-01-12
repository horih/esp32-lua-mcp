# Demo

<div align="center">
  <video src="https://github.com/horih/esp32-lua-mcp/blob/df60e581607a8152e3b3caf52d3637c80b8f874f/sample/log.mp4" type="video/mp4"></video>
</div>

<div align="center">
  <video src="https://github.com/horih/esp32-lua-mcp/blob/df60e581607a8152e3b3caf52d3637c80b8f874f/sample/led.mp4" type="video/mp4"></video>
</div>


# Requires
- esp-idf
  - version 5.5.1
  - vscode plugin 
- uv
  - version 0.9.7
- Gemini CLI
  - version 0.22.4

# Build Project
1. Apply patch 
    ```bash
    cd components/lua
    git apply ../../components.patch
    ```
1. Change to your lan 2.4G ssid and password in `src/main.cc`.
1. Build Project by idf.py

# Setup MCP Server
1. Install Dependencies
    ```
    cd edge-lua-mcp
    uv sync
    ```
1. Register to Gemini in `~/.gemini/settings.json`
    ```
    "mcpServers": {
        "lua_esp32": {
        "command": "D:\\repo\\comike\\edge-lua\\edge-lua-mcp\\.venv\\Scripts\\python.exe", // python実行ファイルのパス
        "args": [
            "D:\\repo\\comike\\edge-lua\\edge-lua-mcp\\main.py" // mcpサーバ用pythonスクリプトのパス
        ],
        "env": {
            "ESP32_HOST": "esp32s3.local" // or IPv4 address
        }
        }
    }
    ```
    
