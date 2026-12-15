#include "ConfigManager.hpp"

#include "../debug/Logger.hpp"
#include "../feather/Feather.hpp"

#include <cstdlib>
#include <fcntl.h>
#include <filesystem>
#include <fstream>
#include <signal.h>

#include "Default.hpp"

void Leaf::setFromLua(lua_State* L, int idx) {
    switch (m_type) {
        case INT:
            m_I = static_cast<int>(lua_tointeger(L, idx));
            break;
        case FLOAT:
            m_F = static_cast<float>(lua_tonumber(L, idx));
            break;
        case BOOL:
            m_B = lua_toboolean(L, idx);
            break;
        case STRING:
            m_S = lua_tostring(L, idx) ? lua_tostring(L, idx) : "";
            break;
    }
}

void Leaf::reset() {
    switch (m_type) {
        case INT:
            m_I = m_defaultI;
            break;

        case FLOAT:
            m_F = m_defaultF;
            break;

        case BOOL:
            m_B = m_defaultB;
            break;

        case STRING:
            m_S = m_defaultS;
            break;
    }
}

void Branch::reset() {
    for (auto& [key, leaf] : m_leaves) {
        leaf->reset();
    }

    for (auto& [key, branch] : m_branches) {
        branch->reset();
    }
}

void Tree::reset() {
    for (auto& [key, branch] : m_branches) {
        branch->reset();
    }
}

Leaf* Branch::getLeaf(const std::string& key) {
    std::unordered_map<std::string, std::unique_ptr<Leaf>>::iterator it = m_leaves.find(key);

    if (it != m_leaves.end()) {
        return it->second.get();
    }

    return nullptr;
}

Leaf* Branch::addLeaf(const std::string& key, Leaf leaf) {
    std::unique_ptr<Leaf>& ref = m_leaves[key];

    if (!ref) {
        ref = std::make_unique<Leaf>(leaf);
    }

    return ref.get();
}

Branch* Branch::getBranch(const std::string& key) {
    std::unordered_map<std::string, std::unique_ptr<Branch>>::iterator it = m_branches.find(key);

    if (it != m_branches.end()) {
        return it->second.get();
    }

    return nullptr;
}

Branch* Branch::addBranch(const std::string& key) {
    std::unique_ptr<Branch>& ref = m_branches[key];

    if (!ref) {
        ref = std::make_unique<Branch>();
    }

    return ref.get();
}

Branch* Tree::getBranch(const std::string& key) {
    std::unordered_map<std::string, std::unique_ptr<Branch>>::iterator it = m_branches.find(key);

    if (it != m_branches.end()) {
        return it->second.get();
    }

    return nullptr;
}

Branch* Tree::addBranch(const std::string& key) {
    std::unique_ptr<Branch>& ref = m_branches[key];

    if (!ref) {
        ref = std::make_unique<Branch>();
    }

    return ref.get();
}

ConfigManager::ConfigManager() {
    m_tree           = std::make_unique<Tree>();

    const char* home = std::getenv("HOME");

    if (!home) {
        Logger::log(LogLevel::ERROR, "HOME not found");
        return;
    }

    m_configPath = std::string(home) + "/.config/feather/feather.lua";

    ensureUserConfigExists();

    // branches

    Branch* input    = m_tree->addBranch("input");
    Branch* layout   = m_tree->addBranch("layout");

    // sub-branches

    Branch* master   = layout->addBranch("master");
    Branch* keyboard = input->addBranch("keyboard");

    // leaves

    keyboard->addLeaf("rules", Leaf(std::string("")));
    keyboard->addLeaf("model", Leaf(std::string("")));
    keyboard->addLeaf("layout", Leaf(std::string("us")));
    keyboard->addLeaf("variant", Leaf(std::string("")));
    keyboard->addLeaf("options", Leaf(std::string("")));

    keyboard->addLeaf("repeat_rate", Leaf(25));
    keyboard->addLeaf("repeat_delay", Leaf(600));

    layout->addLeaf("mode", Leaf(std::string("master")));
    master->addLeaf("factor", Leaf(0.5f));

    // load 'em bitches

    load();
}

ConfigManager::~ConfigManager() {
    if (m_state) {
        lua_close(m_state);

        m_state = nullptr;
    }
}

void ConfigManager::load() {
    if (!recreateLuaState()) {
        return;
    }

    if (!executeConfig(m_configPath)) {
        return;
    }
}

Tree* ConfigManager::root() {
    return m_tree.get();
}

void ConfigManager::reset() {
    m_tree->reset();

    m_monitorConfigs.clear();
    m_deviceRuleConfigs.clear();
    m_startupExecs.clear();
}

bool ConfigManager::reload() {
    Logger::log(LogLevel::INFO, "Reloading config...");

    // first, we reset to defaults
    reset();

    // then we run this shit
    if (!recreateLuaState()) {
        return false;
    }

    if (!executeConfig(m_configPath)) {
        return false;
    }

    // todo: apply new settings to monitors n other

    g_Feather->m_InputManager->reapplyKeyboards();

    g_Feather->m_LayoutManager->reloadConfig();

    return true;
}

bool ConfigManager::executeConfig(const std::string& path) {
    Logger::log(LogLevel::INFO, "Loading config: %s", path.c_str());

    m_startupExecs.clear();

    if (luaL_loadfile(m_state, path.c_str()) != LUA_OK) {
        const char* err = lua_tostring(m_state, -1);
        Logger::log(LogLevel::ERROR, "[LUA] Loadfile failed: %s", err ? err : "unknown");
        lua_pop(m_state, 1);
        m_startupExecs.clear();
        return false;
    }

    lua_sethook(m_state, luaInstructionLimit, LUA_MASKCOUNT, 1000000);

    const int result = lua_pcall(m_state, 0, 0, 0);

    lua_sethook(m_state, nullptr, 0, 0);

    if (result != LUA_OK) {
        const char* err = lua_tostring(m_state, -1);
        Logger::log(LogLevel::ERROR, "[LUA] Runtime failed: %s", err ? err : "unknown");
        lua_pop(m_state, 1);
        m_startupExecs.clear();
        return false;
    }

    if (m_firstLoad) {
        m_firstLoad = false;
    }

    Logger::log(LogLevel::INFO, "Config loaded successfully");
    return true;
}

bool ConfigManager::recreateLuaState() {
    if (m_state) {
        lua_close(m_state);
        m_state = nullptr;
    }

    m_state = luaL_newstate();

    if (!m_state) {
        Logger::log(LogLevel::ERROR, "Failed to create Lua state");
        return false;
    }

    luaL_openlibs(m_state);
    registerFeatherAPI();

    return true;
}

Leaf* ConfigManager::getLeafFromPath(const std::string& path) {
    Branch* branch = nullptr;

    size_t  start  = 0;
    size_t  end    = 0;

    while ((end = path.find('.', start)) != std::string::npos) {
        std::string key = path.substr(start, end - start);

        branch          = branch ? branch->getBranch(key) : m_tree->getBranch(key);

        if (!branch) {
            Logger::log(LogLevel::ERROR, "Invalid config path: %s", path.c_str());
            return nullptr;
        }

        start = end + 1;
    }

    if (!branch) {
        Logger::log(LogLevel::ERROR, "Invalid config path: %s", path.c_str());
        return nullptr;
    }

    std::string leafKey = path.substr(start);
    return branch->getLeaf(leafKey);
}

int ConfigManager::getInt(const std::string& path) {
    Leaf* leaf = getLeafFromPath(path);

    if (!leaf || leaf->m_type != Leaf::INT) {
        return 0;
    }

    return leaf->m_I;
}

float ConfigManager::getFloat(const std::string& path) {
    Leaf* leaf = getLeafFromPath(path);

    if (!leaf || leaf->m_type != Leaf::FLOAT) {
        return 0.f;
    }

    return leaf->m_F;
}

bool ConfigManager::getBool(const std::string& path) {
    Leaf* leaf = getLeafFromPath(path);

    if (!leaf || leaf->m_type != Leaf::BOOL) {
        return false;
    }

    return leaf->m_B;
}

std::string ConfigManager::getString(const std::string& path) {
    Leaf* leaf = getLeafFromPath(path);

    if (!leaf || leaf->m_type != Leaf::STRING) {
        return "";
    }

    return leaf->m_S;
}

int ConfigManager::getDefaultInt(const std::string& path) {
    Leaf* leaf = getLeafFromPath(path);

    if (!leaf || leaf->m_type != Leaf::INT) {
        return 0;
    }

    return leaf->m_defaultI;
}

float ConfigManager::getDefaultFloat(const std::string& path) {
    Leaf* leaf = getLeafFromPath(path);

    if (!leaf || leaf->m_type != Leaf::FLOAT) {
        return 0.f;
    }

    return leaf->m_defaultF;
}

bool ConfigManager::getDefaultBool(const std::string& path) {
    Leaf* leaf = getLeafFromPath(path);

    if (!leaf || leaf->m_type != Leaf::BOOL) {
        return false;
    }

    return leaf->m_defaultB;
}

std::string ConfigManager::getDefaultString(const std::string& path) {
    Leaf* leaf = getLeafFromPath(path);

    if (!leaf || leaf->m_type != Leaf::STRING) {
        return "";
    }

    return leaf->m_defaultS;
}

void ConfigManager::parseTable(int index, Branch* branch) {
    index = lua_absindex(m_state, index);

    lua_pushnil(m_state);

    while (lua_next(m_state, index)) {
        if (!lua_isstring(m_state, -2)) {
            lua_pop(m_state, 1);
            continue;
        }

        std::string key  = lua_tostring(m_state, -2);
        Leaf*       leaf = branch->getLeaf(key);

        if (leaf) {
            parseValue(-1, leaf);
            lua_pop(m_state, 1);
            continue;
        }

        Branch* child = branch->getBranch(key);

        if (child) {
            if (lua_istable(m_state, -1)) {
                parseTable(-1, child);
            }

            lua_pop(m_state, 1);
            continue;
        }

        Logger::log(LogLevel::WARN, "Unknown config key ignored: %s", key.c_str());
        lua_pop(m_state, 1);
    }
}

void ConfigManager::parseValue(int index, Leaf* leaf) {
    leaf->setFromLua(m_state, index);
}

void ConfigManager::ensureUserConfigExists() {
    namespace fs         = std::filesystem;

    fs::path        dir  = fs::path(std::getenv("HOME")) / ".config" / "feather";
    fs::path        file = dir / "feather.lua";

    std::error_code ec;
    fs::create_directories(dir, ec);

    if (ec) {
        Logger::log(LogLevel::ERROR, "Failed creating config dir");
        return;
    }

    if (fs::exists(file)) {
        return;
    }

    Logger::log(LogLevel::INFO, "Creating feather config file");

    std::ofstream ofs(file, std::ios::binary);

    if (!ofs.is_open()) {
        Logger::log(LogLevel::ERROR, "Failed opening config file");
        return;
    }

    ofs.write(reinterpret_cast<const char*>(FEATHER_DEFAULT_CONFIG_BYTES), sizeof(FEATHER_DEFAULT_CONFIG_BYTES));
}

int ConfigManager::configureBranch(lua_State* L) {
    ConfigManager* self   = static_cast<ConfigManager*>(lua_touserdata(L, lua_upvalueindex(1)));

    Branch*        branch = static_cast<Branch*>(lua_touserdata(L, lua_upvalueindex(2)));

    if (!self || !branch) {
        return luaL_error(L, "Config branch missing!");
    }

    luaL_checktype(L, 1, LUA_TTABLE);

    self->parseTable(1, branch);
    return 0;
}

void ConfigManager::luaInstructionLimit(lua_State* L, lua_Debug*) {
    luaL_error(L, "Lua config exceeded instruction limit");
}

int ConfigManager::exec(lua_State* L) {
    ConfigManager* self = static_cast<ConfigManager*>(lua_touserdata(L, lua_upvalueindex(1)));

    if (!self) {
        return luaL_error(L, "ConfigManager missing!");
    }

    self->handleExec(luaL_checkstring(L, 1));
    return 0;
}

int ConfigManager::execOnce(lua_State* L) {
    ConfigManager* self = static_cast<ConfigManager*>(lua_touserdata(L, lua_upvalueindex(1)));

    if (!self) {
        return luaL_error(L, "ConfigManager missing!");
    }

    self->handleExecOnce(luaL_checkstring(L, 1));
    return 0;
}

void ConfigManager::runStartupExecs() {
    for (const std::string& command : m_startupExecs) {
        execProc(command.c_str());
    }

    m_startupExecs.clear();
}

void ConfigManager::handleExecOnce(const std::string& command) {
    if (!m_firstLoad) {
        return;
    }

    m_startupExecs.emplace_back(command);
}

void ConfigManager::handleExec(const std::string& command) {
    if (m_firstLoad) {
        m_startupExecs.emplace_back(command);
        return;
    }

    execProc(command.c_str());
}

std::optional<pid_t> ConfigManager::execProc(const char* cmd) {
    if (!cmd) {
        Logger::log(LogLevel::ERROR, "ExecProc called with null command");
        return std::nullopt;
    }

    pid_t pid = fork();

    if (pid < 0) {
        Logger::log(LogLevel::ERROR, "Failed to fork process for command: %s", cmd);
        return std::nullopt;
    }

    if (pid == 0) {
        sigset_t set;

        sigemptyset(&set);
        sigprocmask(SIG_SETMASK, &set, nullptr);

        int fd = open("/dev/null", O_RDWR);

        if (fd >= 0) {
            dup2(fd, STDOUT_FILENO);
            dup2(fd, STDERR_FILENO);

            if (fd > 2) {
                close(fd);
            }
        }

        execl("/bin/sh", "sh", "-c", cmd, nullptr);

        _exit(1);
    }

    return pid;
}

int ConfigManager::monitor(lua_State* L) {
    if (!lua_istable(L, 1)) {
        return luaL_error(L, "feather.monitor expects a table");
    }

    ConfigManager* self = static_cast<ConfigManager*>(lua_touserdata(L, lua_upvalueindex(1)));

    if (!self) {
        return luaL_error(L, "ConfigManager missing!");
    }

    MonitorConfig config;

    lua_getfield(L, 1, "output");

    if (lua_isnil(L, -1)) {
        lua_pop(L, 1);
        return luaL_error(L, "feather.monitor: missing required field 'output'");
    }

    if (lua_type(L, -1) != LUA_TSTRING) {
        lua_pop(L, 1);
        return luaL_error(L, "feather.monitor: 'output' must be a string");
    }

    config.m_outputName = lua_tostring(L, -1);
    lua_pop(L, 1);

    lua_getfield(L, 1, "mode");

    if (lua_isnil(L, -1)) {
        lua_pop(L, 1);
        return luaL_error(L, "feather.monitor: missing required field 'mode'");
    }

    if (lua_type(L, -1) != LUA_TSTRING) {
        lua_pop(L, 1);

        return luaL_error(L, "feather.monitor: 'mode' must be a string like \"1920x1080@120\"");
    }

    const char* modeString = lua_tostring(L, -1);

    int         width      = 0;
    int         height     = 0;

    float       refresh    = 0.00;

    int         parsed     = std::sscanf(modeString, "%dx%d@%f", &width, &height, &refresh);

    lua_pop(L, 1);

    if (parsed != 3) {
        return luaL_error(L, "feather.monitor: invalid mode '%s', expected WIDTHxHEIGHT@REFRESH", modeString);
    }

    if (width <= 0) {
        return luaL_error(L, "feather.monitor: mode width must be greater than 0");
    }

    if (height <= 0) {
        return luaL_error(L, "feather.monitor: mode height must be greater than 0");
    }

    if (refresh <= 0) {
        return luaL_error(L, "feather.monitor: mode refresh must be greater than 0");
    }

    config.m_width   = width;
    config.m_height  = height;
    config.m_refresh = refresh;

    Logger::log(LogLevel::INFO, "Registered monitor config: %s %dx%d@%.3f", config.m_outputName.c_str(), config.m_width, config.m_height, config.m_refresh);

    self->m_monitorConfigs.push_back(std::move(config));

    return 0;
}

MonitorConfig* ConfigManager::getMonitorConfig(const std::string& name) {
    for (MonitorConfig& config : m_monitorConfigs) {
        if (config.m_outputName == name) {
            return &config;
        }
    }

    return nullptr;
}

DeviceRuleConfig* ConfigManager::getDeviceRuleConfig(const std::string& name) {
    for (DeviceRuleConfig& config : m_deviceRuleConfigs) {
        if (config.m_deviceName == name) {
            return &config;
        }
    }

    return nullptr;
}

int ConfigManager::deviceRule(lua_State* L) {
    if (!lua_istable(L, 1)) {
        return luaL_error(L, "feather.devicerule expects a table");
    }

    ConfigManager* self = static_cast<ConfigManager*>(lua_touserdata(L, lua_upvalueindex(1)));

    if (!self) {
        return luaL_error(L, "ConfigManager missing!");
    }

    DeviceRuleConfig config;

    lua_getfield(L, 1, "name");
    config.m_deviceName = luaL_checkstring(L, -1);
    lua_pop(L, 1);

    lua_getfield(L, 1, "rules");
    config.m_rules = lua_isnil(L, -1) ? self->getString("input.keyboard.rules") : luaL_checkstring(L, -1);
    lua_pop(L, 1);

    lua_getfield(L, 1, "model");
    config.m_model = lua_isnil(L, -1) ? self->getString("input.keyboard.model") : luaL_checkstring(L, -1);
    lua_pop(L, 1);

    lua_getfield(L, 1, "layout");
    config.m_layout = lua_isnil(L, -1) ? self->getString("input.keyboard.layout") : luaL_checkstring(L, -1);
    lua_pop(L, 1);

    lua_getfield(L, 1, "variant");
    config.m_variant = lua_isnil(L, -1) ? self->getString("input.keyboard.variant") : luaL_checkstring(L, -1);
    lua_pop(L, 1);

    lua_getfield(L, 1, "options");
    config.m_options = lua_isnil(L, -1) ? self->getString("input.keyboard.options") : luaL_checkstring(L, -1);
    lua_pop(L, 1);

    lua_getfield(L, 1, "repeat_rate");
    config.m_repeatRate = lua_isnil(L, -1) ? self->getInt("input.keyboard.repeat_rate") : luaL_checkinteger(L, -1);
    lua_pop(L, 1);

    lua_getfield(L, 1, "repeat_delay");
    config.m_repeatDelay = lua_isnil(L, -1) ? self->getInt("input.keyboard.repeat_delay") : luaL_checkinteger(L, -1);
    lua_pop(L, 1);

    self->m_deviceRuleConfigs.push_back(std::move(config));

    return 0;
}

void ConfigManager::registerFeatherAPI() {
    lua_newtable(m_state);

    const int featherIndex = lua_absindex(m_state, -1);

    for (const auto& [name, branch] : m_tree->m_branches) {
        lua_pushlightuserdata(m_state, this);
        lua_pushlightuserdata(m_state, branch.get());

        lua_pushcclosure(m_state, configureBranch, 2);
        lua_setfield(m_state, featherIndex, name.c_str());
    }

    lua_pushlightuserdata(m_state, this);
    lua_pushcclosure(m_state, monitor, 1);
    lua_setfield(m_state, featherIndex, "monitor");

    lua_pushlightuserdata(m_state, this);
    lua_pushcclosure(m_state, deviceRule, 1);
    lua_setfield(m_state, featherIndex, "devicerule");

    lua_pushlightuserdata(m_state, this);
    lua_pushcclosure(m_state, exec, 1);
    lua_setfield(m_state, featherIndex, "exec");

    lua_pushlightuserdata(m_state, this);
    lua_pushcclosure(m_state, execOnce, 1);
    lua_setfield(m_state, featherIndex, "execonce");

    lua_setglobal(m_state, "feather");
}