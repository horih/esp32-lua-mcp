import os
import httpx
from mcp.server.fastmcp import FastMCP
import asyncio
import json
from typing import List, Dict, Any, Callable, Coroutine

ESP32_HOST = os.getenv("ESP32_HOST", "192.168.11.109")
ESP32_API_BASE_URL = f"http://{ESP32_HOST}/api/v1"

mcp = FastMCP("ESP32 Core")
http_client = httpx.AsyncClient(timeout=10.0)


@mcp.tool()
async def run_lua_script_on_device(script_code: str) -> str:
    run_url = f"{ESP32_API_BASE_URL}/run"
    try:
        response = await http_client.post(run_url, content=script_code)
        response.raise_for_status()
        if response.status_code == 202:
            return "Script accepted."
        else:
            return (
                f"Unexpected status: {response.status_code}\nResponse: {response.text}"
            )
    except httpx.RequestError as e:
        return f"Network Error: {str(e)}"
    except httpx.HTTPStatusError as e:
        return f"HTTP Error: {e.response.status_code}\nResponse: {e.response.text}"
    except Exception as e:
        return f"Unexpected Error: {str(e)}"


def _generate_docstring(
    module_name: str,
    func_name: str,
    description: str,
    parameters: List[Dict[str, Any]],
    returns: str,
) -> str:
    """Generates a Python docstring from the ESP32's capability metadata."""
    param_docstrings = [
        f"        {p['name']} ({p['type']}): {p['description']}" for p in parameters
    ]
    args_section = "\n".join(param_docstrings)

    lua_example_params = ", ".join([p["name"] for p in parameters])
    lua_example = f"{module_name}.{func_name}({lua_example_params})"

    return f"""
    {description}

    This tool constructs and executes a specific Lua script on the ESP32.

    Args:
{args_section}

    Returns:
        (str): A message indicating the execution status.

    Lua Equivalent:
        `{lua_example}`
    """


def _create_dynamic_tool_function(
    module_name: str,
    func_name: str,
    parameters: List[Dict[str, Any]],
    docstring: str,
) -> Callable[..., Coroutine[Any, Any, str]]:
    lua_param_placeholders = [f"{{{p['name']}}}" for p in parameters]
    script_template = f"{module_name}.{func_name}({', '.join(lua_param_placeholders)})"

    async def dynamic_tool(*args: Any, **kwargs: Any) -> str:
        param_values = {}
        for i, param_def in enumerate(parameters):
            p_name = param_def["name"]
            if i < len(args):
                param_values[p_name] = args[i]
            elif p_name in kwargs:
                param_values[p_name] = kwargs[p_name]
            else:
                raise ValueError(f"Missing arg for {func_name}: {p_name}")

        final_lua_script = script_template
        for name, value in param_values.items():
            lua_value = json.dumps(value) if isinstance(value, str) else str(value)
            final_lua_script = final_lua_script.replace(f"{{{name}}}", lua_value)

        return await run_lua_script_on_device(final_lua_script)

    dynamic_tool.__name__ = f"{module_name}_{func_name}"
    dynamic_tool.__qualname__ = f"{module_name}_{func_name}"
    dynamic_tool.__doc__ = docstring

    return dynamic_tool


async def discover_and_register_tools():
    capabilities_url = f"{ESP32_API_BASE_URL}/capabilities"
    try:
        print(f"Discovering tools from {capabilities_url}...")
        response = await http_client.get(capabilities_url)
        response.raise_for_status()
        capabilities = response.json()

        tool_count = 0
        for module in capabilities:
            for func in module["functions"]:
                tool_name = f"{module['name']}_{func['name']}"

                docstring = _generate_docstring(
                    module["name"],
                    func["name"],
                    func["description"],
                    func["parameters"],
                    func["returns"],
                )

                tool_function = _create_dynamic_tool_function(
                    module["name"],
                    func["name"],
                    func["parameters"],
                    docstring,
                )
                mcp.tool(name=tool_name)(tool_function)
                tool_count += 1
        print(f"Successfully registered {tool_count} tools from ESP32.")
    except httpx.RequestError as e:
        print(f"Tool Discovery Network Error: {e}. Check ESP32_HOST and network.")
    except Exception as e:
        print(f"Tool Discovery Error: {e}")


if __name__ == "__main__":
    try:
        asyncio.run(discover_and_register_tools())

        print("Starting MCP server...")
        mcp.run(transport="stdio")
    except KeyboardInterrupt:
        print("Server shut down.")
    finally:
        try:
            loop = asyncio.get_running_loop()
            if loop.is_running():
                loop.create_task(http_client.aclose())
            else:
                asyncio.run(http_client.aclose())
        except RuntimeError:
            asyncio.run(http_client.aclose())
