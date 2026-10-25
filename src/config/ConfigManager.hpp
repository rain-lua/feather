#pragma once

#include <cstdint>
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

    Type        m_type;

    int         m_I        = 0;
    float       m_F        = 0.f;
    bool        m_B        = false;
    std::string m_S        = "";

    int         m_defaultI = 0;
    float       m_defaultF = 0.f;
    bool        m_defaultB = false;
    std::string m_defaultS = "";

    Leaf(int value) : m_type(INT), m_I(value), m_defaultI(value) {}
    Leaf(float value) : m_type(FLOAT), m_F(value), m_defaultF(value) {}
    Leaf(bool value) : m_type(BOOL), m_B(value), m_defaultB(value) {}
    Leaf(std::string value) : m_type(STRING), m_S(value), m_defaultS(std::move(value)) {}

    void reset();
    void setFromLua(lua_State* L, int idx);
};

class Branch {
  public:
    std::unordered_map<std::string, std::unique_ptr<Branch>> m_branches;
    std::unordered_map<std::string, std::unique_ptr<Leaf>>   m_leaves;

    Branch*                                                  getBranch(const std::string& key);
    Leaf*                                                    getLeaf(const std::string& key);

    Branch*                                                  addBranch(const std::string& key);
    Leaf*                                                    addLeaf(const std::string& key, Leaf leaf);

    void                                                     reset();
};

class Tree {
  public:
    std::unordered_map<std::string, std::unique_ptr<Branch>> m_branches;

    Branch*                                                  getBranch(const std::string& key);
    Branch*                                                  addBranch(const std::string& key);

    void                                                     reset();
};

struct MonitorConfig {
    std::string m_outputName;

    int         m_width   = 0;
    int         m_height  = 0;

    float       m_refresh = 0.0f;
};

struct DeviceRuleConfig {
    std::string m_deviceName;

    std::string m_rules       = "";
    std::string m_model       = "";
    std::string m_layout      = "";
    std::string m_variant     = "";
    std::string m_options     = "";

    int         m_repeatRate  = 0;
    int         m_repeatDelay = 0;
};

class ConfigManager {
  public:
    ConfigManager();
    ~ConfigManager();

    // ----------------------------------------------------

    lua_State*                    m_state = nullptr;

    // ----------------------------------------------------

    void                          load();
    void                          ensureUserConfigExists();

    static int                    monitor(lua_State* L);
    static int                    exec(lua_State* L);
    static int                    execOnce(lua_State* L);
    static int                    deviceRule(lua_State* L);

    static int                    configureBranch(lua_State* L);

    static void                   luaInstructionLimit(lua_State* L, lua_Debug* ar);

    void                          registerFeatherAPI();

    void                          handleExec(const std::string& command);
    void                          handleExecOnce(const std::string& command);

    void                          runStartupExecs();

    std::optional<pid_t>          execProc(const char* name);

    Tree*                         root();

    bool                          reload();

    int                           getInt(const std::string& path);
    float                         getFloat(const std::string& path);
    bool                          getBool(const std::string& path);
    std::string                   getString(const std::string& path);

    int                           getDefaultInt(const std::string& path);
    float                         getDefaultFloat(const std::string& path);
    bool                          getDefaultBool(const std::string& path);
    std::string                   getDefaultString(const std::string& path);

    // ----------------------------------------------------

    std::vector<MonitorConfig>    m_monitorConfigs;
    std::vector<DeviceRuleConfig> m_deviceRuleConfigs;

    MonitorConfig*                getMonitorConfig(const std::string& name);
    DeviceRuleConfig*             getDeviceRuleConfig(const std::string& name);

    std::string                   m_configPath;
    std::unique_ptr<Tree>         m_tree;

    std::vector<std::string>      m_startupExecs;

  private:
    bool  m_firstLoad = true;

    Leaf* getLeafFromPath(const std::string& path);

    void  parseTable(int index, Branch* branch);
    void  parseValue(int index, Leaf* leaf);

    void  reset();

    bool  recreateLuaState();
    bool  executeConfig(const std::string& path);
};