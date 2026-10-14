#pragma once

#include <fcntl.h>
#include <lua.hpp>
#include <memory>
#include <optional>
#include <signal.h>
#include <string>
#include <sys/types.h>
#include <unordered_map>
#include <vector>

class Leaf {
  public:
    enum Type { INT, FLOAT, BOOL, STRING };

    Leaf(int v) : m_type(INT), m_I(v) {}
    Leaf(float v) : m_type(FLOAT), m_F(v) {}
    Leaf(bool v) : m_type(BOOL), m_B(v) {}
    Leaf(const std::string& v) : m_type(STRING), m_S(v) {}

    Type        m_type;

    int         m_I;
    float       m_F;
    bool        m_B;
    std::string m_S;

    void        setFromLua(lua_State* L, int idx);
};

class Tree {
  public:
    std::unordered_map<std::string, std::unique_ptr<Tree>> m_trees;
    std::unordered_map<std::string, std::unique_ptr<Leaf>> m_leaves;

    Tree*                                                  getTree(const std::string& key);
    Leaf*                                                  getLeaf(const std::string& key);

    Tree*                                                  addTree(const std::string& key);
    Leaf*                                                  addLeaf(const std::string& key, Leaf leaf);
};

struct MonitorConfig {
    std::string m_name;

    int32_t     m_width   = 0;
    int32_t     m_height  = 0;

    float       m_refresh = 0.0f;
};

struct DeviceRuleConfig {
    std::string m_deviceName;

    std::string m_layout;

    int32_t     m_repeatRate  = 25;
    int32_t     m_repeatDelay = 600;
};

class ConfigManager {
  public:
    ConfigManager();
    ~ConfigManager();

    bool                          load(const std::string& path);
    void                          ensureUserConfigExists();

    static int                    monitor(lua_State* L);
    static int                    exec(lua_State* L);

    static int                    deviceRule(lua_State* L);

    static int                    treeIndex(lua_State* L);
    static int                    treeNewIndex(lua_State* L);
    static int                    configureTree(lua_State* L);

    static void                   luaInstructionLimit(lua_State* L, lua_Debug* ar); // so while true do end doesn't halt

    void                          registerFeatherAPI();

    void                          handleExec(const std::string& command);
    void                          runStartupExecs();

    std::optional<pid_t>          execProc(const char* name);

    Tree*                         root();

    int                           getInt(const std::string& path);
    float                         getFloat(const std::string& path);
    bool                          getBool(const std::string& path);
    std::string                   getString(const std::string& path);

    std::vector<MonitorConfig>    m_monitorConfigs;
    std::vector<DeviceRuleConfig> m_deviceRuleConfigs;

    MonitorConfig*                getMonitorConfig(const std::string& name);
    DeviceRuleConfig*             getDeviceRuleConfig(const std::string& name);

    std::string                   m_configPath;

    lua_State*                    m_state;
    std::unique_ptr<Tree>         m_rootTree;

    std::vector<std::string>      m_startupExecs;

  private:
    bool  m_firstLoad = true;

    Leaf* getLeafFromPath(const std::string& path);

    void  parseTable(int index, Tree* node);
    void  parseValue(int index, Leaf* leaf);

    void  registerTree(lua_State* L, Tree* tree);
};