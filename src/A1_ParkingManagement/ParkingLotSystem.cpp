#include "ParkingLotSystem.h"

#include <cstdio>
#include <cstring>
#include <fstream>
#include <iomanip>

namespace parking {

namespace {

// 等待车辆只允许从 N/S 两个实际入口进入。
bool isValidGate(char gate) {
    return gate == 'N' || gate == 'S';
}

// 虚拟时间只在 0~1439 分钟之间循环，跨过午夜后从 0 重新开始。
int normalizeMinute(int minute) {
    minute %= 24 * 60;
    if (minute < 0) {
        minute += 24 * 60;
    }
    return minute;
}

}  // namespace

// 构造时一次性创建所有成员：
// - 配置和费率策略；
// - 地上有序表、地下栈、南北等待队列；
// - 动态车位占用数组。
ParkingLotSystem::ParkingLotSystem(const ParkingConfig& config)
    : config_(config),
      feePolicy_(config),
      ground_(),
      underground_(config.undergroundCapacity),
      northLane_('N', config.waitingLaneCapacity),
      southLane_('S', config.waitingLaneCapacity),
      northSlots_(nullptr),
      southSlots_(nullptr),
      clock_(8 * 60),
      totalEntered_(0),
      totalExited_(0),
      totalRevenueFen_(0),
      totalRelocated_(0) {
    northSlots_ = new bool[config_.northGroundCapacity]();
    southSlots_ = new bool[config_.southGroundCapacity]();
}

ParkingLotSystem::~ParkingLotSystem() {
    delete[] northSlots_;
    delete[] southSlots_;
}

// reset() 必须同时清空四类状态：车辆容器、车位数组、计数器和虚拟时间。
// 如果只清空容器而不清车位数组，下一次入场会误判“车位已占用”。
void ParkingLotSystem::reset() {
    ground_.clear();
    underground_.clear();
    while (!northLane_.empty()) {
        Vehicle ignored;
        northLane_.dequeue(ignored);
    }
    while (!southLane_.empty()) {
        Vehicle ignored;
        southLane_.dequeue(ignored);
    }
    for (int i = 0; i < config_.northGroundCapacity; ++i) {
        northSlots_[i] = false;
    }
    for (int i = 0; i < config_.southGroundCapacity; ++i) {
        southSlots_[i] = false;
    }
    clock_ = 8 * 60;
    totalEntered_ = 0;
    totalExited_ = 0;
    totalRevenueFen_ = 0;
    totalRelocated_ = 0;
}

// setClock/advanceClock 只改变虚拟时间，不主动触发等待队列补位。
void ParkingLotSystem::setClock(int minuteOfDay) {
    clock_ = normalizeMinute(minuteOfDay);
}

void ParkingLotSystem::advanceClock(int minutes) {
    clock_ = normalizeMinute(clock_ + minutes);
}

int ParkingLotSystem::clock() const {
    return clock_;
}

// 车牌唯一性必须覆盖所有可能保存车辆的位置，否则同一个车牌可能
// 同时出现在地上和等待队列中，离场时就无法确定操作哪一辆车。
bool ParkingLotSystem::containsAnywhere(const char* plate) const {
    return ground_.contains(plate) || underground_.contains(plate) ||
           northLane_.contains(plate) || southLane_.contains(plate);
}

// 地上车位使用 bool 数组记录占用情况。
// 返回值为数组下标，因此调用者保存到 Vehicle 时要再 +1 转成面向用户的车位号。
int ParkingLotSystem::findFreeGroundSlot(char gate) const {
    const bool* slots = gate == 'N' ? northSlots_ : southSlots_;
    const int capacity =
        gate == 'N' ? config_.northGroundCapacity : config_.southGroundCapacity;
    for (int i = 0; i < capacity; ++i) {
        if (!slots[i]) {
            return i;
        }
    }
    return -1;
}

// 停入地上的完整步骤：
// 1. 找到空车位；
// 2. 复制 Vehicle 并补齐区域、车位号、入场时间；
// 3. 插入按车牌排序的链表；
// 4. 把对应 bool 车位标记为占用。
bool ParkingLotSystem::parkInGround(const Vehicle& request, int currentMinute) {
    const int slot = findFreeGroundSlot(request.gate);
    if (slot < 0) {
        return false;
    }

    Vehicle vehicle = request;
    vehicle.level = 'G';
    vehicle.slotId = slot + 1;
    vehicle.entryMinute = currentMinute;
    if (!ground_.insert(vehicle)) {
        return false;
    }

    if (request.gate == 'N') {
        northSlots_[slot] = true;
    } else {
        southSlots_[slot] = true;
    }
    return true;
}

// 地下停车不分配具体车位号，车辆顺序由 UndergroundStack 的栈顶关系决定。
bool ParkingLotSystem::parkUnderground(const Vehicle& request, int currentMinute) {
    Vehicle vehicle = request;
    vehicle.entryMinute = currentMinute;
    return underground_.push(vehicle);
}

// 进入等待队列时 entryMinute 仍为 0，只有真正补位停入后才开始计费。
bool ParkingLotSystem::parkWaitingOrQueue(const Vehicle& request, int currentMinute) {
    Vehicle waiting = request;
    waiting.level = 'W';
    waiting.slotId = 0;
    waiting.requestMinute = currentMinute;
    waiting.entryMinute = 0;
    return laneForGate(request.gate).enqueue(waiting);
}

// 入场总流程：参数校验 -> 重复检查 -> 地上 -> 地下 -> 等待队列。
// 这个顺序就是题目规定的“先地上，后地下”，地上/地下满后才允许等待。
bool ParkingLotSystem::enterVehicle(const char* plate, char gate, int requestMinute,
                                    char* result, int resultSize) {
    char normalized[kMaxPlateLength];
    if (!normalizePlate(plate, normalized, kMaxPlateLength)) {
        copyText(result, resultSize, "车牌格式错误：只允许5至12位数字或英文字母。");
        return false;
    }
    if (!isValidGate(gate)) {
        copyText(result, resultSize, "入口方向错误：只能选择 N 或 S。");
        return false;
    }
    if (containsAnywhere(normalized)) {
        copyText(result, resultSize, "该车牌已存在于场内或等待通道。");
        return false;
    }

    Vehicle request;
    copyText(request.plate, kMaxPlateLength, normalized);
    request.gate = gate;
    request.level = 'W';
    request.requestMinute = requestMinute;
    request.entryMinute = 0;

    // 题目要求“停车顺序先地上，后地下”。优先使用入口对应方向的地上区；
    // 该方向满后，再检查另一方向的地上区，两个地上区都满才进入地下。
    Vehicle preferredGround = request;
    Vehicle alternateGround = request;
    alternateGround.gate = gate == 'N' ? 'S' : 'N';

    if (parkInGround(preferredGround, requestMinute) ||
        parkInGround(alternateGround, requestMinute)) {
        ++totalEntered_;
        copyText(result, resultSize, "车辆已停入地上车位。");
        return true;
    }
    if (parkUnderground(request, requestMinute)) {
        ++totalEntered_;
        copyText(result, resultSize, "地上车位已满，车辆已停入地下车位。");
        return true;
    }
    if (parkWaitingOrQueue(request, requestMinute)) {
        copyText(result, resultSize, "场内已满，车辆进入单车道等待通道。");
        return true;
    }

    copyText(result, resultSize, "等待通道也已满，车辆无法入场。");
    return false;
}

// 离场总流程：先判断车辆在地上还是地下 -> 更新车位 -> 计算时长和费用
// -> 累加统计 -> 尝试让等待车辆补位。
// 地上用有序表删除；地下用辅助栈删除，两种情况不能混用。
bool ParkingLotSystem::exitVehicle(const char* plate, int exitMinute, Vehicle& removed,
                                   int& durationMinutes, int& feeFen, char* result,
                                   int resultSize) {
    char normalized[kMaxPlateLength];
    if (!normalizePlate(plate, normalized, kMaxPlateLength)) {
        copyText(result, resultSize, "车牌格式错误。");
        return false;
    }

    durationMinutes = 0;
    feeFen = 0;
    bool removedSuccessfully = false;

    Vehicle groundVehicle;
    if (ground_.remove(normalized, groundVehicle)) {
        if (groundVehicle.gate == 'N') {
            northSlots_[groundVehicle.slotId - 1] = false;
        } else {
            southSlots_[groundVehicle.slotId - 1] = false;
        }
        removed = groundVehicle;
        removedSuccessfully = true;
    } else {
        int movedCount = 0;
        if (underground_.removeByPlate(normalized, removed, movedCount)) {
            totalRelocated_ += movedCount;
            removedSuccessfully = true;
        }
    }

    if (!removedSuccessfully) {
        copyText(result, resultSize, "未找到该在场车辆。若车辆仍在等待，请使用取消等待功能。");
        return false;
    }

    durationMinutes = exitMinute - removed.entryMinute;
    if (durationMinutes < 0) {
        durationMinutes += 24 * 60;
    }
    feeFen = feePolicy_.calculateFeeFen(removed.level, durationMinutes);
    ++totalExited_;
    totalRevenueFen_ += feeFen;
    dispatchWaiting();

    std::snprintf(result, resultSize,
                  "车辆离场成功：区域=%c，时长=%d分钟，费用=%.2f元。",
                  removed.level, durationMinutes, feeFen / 100.0);
    return true;
}

// 等待车辆不产生停车费，只从队列中删除，并保持其余等待车辆相对顺序不变。
bool ParkingLotSystem::cancelWaiting(const char* plate, Vehicle& removed) {
    char normalized[kMaxPlateLength];
    if (!normalizePlate(plate, normalized, kMaxPlateLength)) {
        return false;
    }
    return northLane_.cancel(normalized, removed) || southLane_.cancel(normalized, removed);
}

// 改名不是简单修改字符串：地上有序表依赖车牌排序，
// 因此 GroundOrderedList 会先删除旧节点，再插入新车牌节点。
bool ParkingLotSystem::renameVehicle(const char* oldPlate, const char* newPlate) {
    char oldNormalized[kMaxPlateLength];
    char newNormalized[kMaxPlateLength];
    if (!normalizePlate(oldPlate, oldNormalized, kMaxPlateLength) ||
        !normalizePlate(newPlate, newNormalized, kMaxPlateLength)) {
        return false;
    }
    if (std::strcmp(oldNormalized, newNormalized) == 0) {
        return true;
    }
    if (containsAnywhere(newNormalized)) {
        return false;
    }

    if (ground_.contains(oldNormalized)) {
        return ground_.rename(oldNormalized, newNormalized);
    }
    if (underground_.contains(oldNormalized)) {
        return underground_.rename(oldNormalized, newNormalized);
    }
    if (northLane_.contains(oldNormalized)) {
        return northLane_.rename(oldNormalized, newNormalized);
    }
    if (southLane_.contains(oldNormalized)) {
        return southLane_.rename(oldNormalized, newNormalized);
    }
    return false;
}

// 查询顺序只影响搜索代价，不改变车辆状态。
// 找到后返回容器内部 Vehicle 的地址，调用者只应短暂读取该结果。
const Vehicle* ParkingLotSystem::queryVehicle(const char* plate) const {
    char normalized[kMaxPlateLength];
    if (!normalizePlate(plate, normalized, kMaxPlateLength)) {
        return nullptr;
    }

    const Vehicle* found = ground_.find(normalized);
    if (found != nullptr) {
        return found;
    }
    found = underground_.find(normalized);
    if (found != nullptr) {
        return found;
    }
    found = northLane_.find(normalized);
    if (found != nullptr) {
        return found;
    }
    return southLane_.find(normalized);
}

// 用统一函数把入口字符映射到等待队列，避免业务代码重复写 if (gate == 'N')。
WaitingLane& ParkingLotSystem::laneForGate(char gate) {
    return gate == 'N' ? northLane_ : southLane_;
}

const WaitingLane& ParkingLotSystem::laneForGate(char gate) const {
    return gate == 'N' ? northLane_ : southLane_;
}

// 补位循环会持续到南北两个队首都无法停车为止。
// 每成功补位一辆，就可能腾出下一轮机会，因此使用 while (moved)。
void ParkingLotSystem::dispatchWaiting() {
    bool moved = true;
    while (moved) {
        moved = false;
        for (int i = 0; i < 2; ++i) {
            const char gate = i == 0 ? 'N' : 'S';
            WaitingLane& lane = laneForGate(gate);
            Vehicle front;
            if (!lane.front(front)) {
                continue;
            }

            Vehicle entered;
            if (parkInGround(front, clock_) || parkUnderground(front, clock_)) {
                lane.dequeue(entered);
                ++totalEntered_;
                moved = true;
            }
        }
    }
}

// 批量入场只是文件读取层，业务规则仍全部交给 enterVehicle()。
// 这样文件、随机输入和手动输入共享同一套合法性检查。
bool ParkingLotSystem::loadBatchEntries(const char* fileName, char* error, int errorSize) {
    std::ifstream input(fileName);
    if (!input) {
        copyText(error, errorSize, "无法打开批量入场文件。");
        return false;
    }

    int added = 0;
    char plate[kMaxPlateLength];
    char gate = 'N';
    while (input >> plate >> gate) {
        if (plate[0] == '#') {
            char rest[128];
            input.getline(rest, 128);
            continue;
        }
        char message[128];
        if (enterVehicle(plate, gate, clock_, message, 128)) {
            advanceClock(2);
            ++added;
        }
    }
    std::snprintf(error, errorSize, "批量入场完成，共读取 %d 辆车辆。", added);
    return added > 0;
}

// 状态文件使用分区标记，而不是只保存车辆列表：
// 地上必须记录车位号；地下必须保留栈底到栈顶顺序；等待队列必须保留队首顺序。
bool ParkingLotSystem::saveState(const char* fileName) const {
    std::ofstream output(fileName);
    if (!output) {
        return false;
    }

    output << "PARKING_STATE 1\n";
    output << "CLOCK " << clock_ << '\n';
    output << "STATS " << totalEntered_ << ' ' << totalExited_ << ' '
           << totalRevenueFen_ << ' ' << totalRelocated_ << '\n';

    output << "GROUND_BEGIN " << ground_.size() << '\n';
    ground_.saveToStream(output);
    output << "GROUND_END\n";

    output << "UNDERGROUND_BEGIN " << underground_.size() << '\n';
    underground_.saveBottomToTop(output);
    output << "UNDERGROUND_END\n";

    output << "WAITING_BEGIN " << northLane_.size() << ' ' << southLane_.size() << '\n';
    northLane_.saveToStream(output);
    southLane_.saveToStream(output);
    output << "WAITING_END\n";
    return true;
}

// 载入前先 reset()，防止旧状态与文件内容混合。
// 读取时按当前区域标记选择重建方法，同时恢复车位占用和统计数据。
bool ParkingLotSystem::loadState(const char* fileName, char* error, int errorSize) {
    std::ifstream input(fileName);
    if (!input) {
        copyText(error, errorSize, "无法打开状态文件。");
        return false;
    }

    reset();
    char line[256];
    enum Section { NONE, GROUND, UNDERGROUND, WAITING };
    Section section = NONE;
    int loadedGround = 0;
    int loadedUnderground = 0;
    int loadedWaiting = 0;

    while (input.getline(line, 256)) {
        if (line[0] == '\0' || line[0] == '#') {
            continue;
        }
        if (std::strncmp(line, "CLOCK ", 6) == 0) {
            int value = 0;
            if (std::sscanf(line, "CLOCK %d", &value) == 1) {
                clock_ = normalizeMinute(value);
            }
            continue;
        }
        if (std::strncmp(line, "STATS ", 6) == 0) {
            std::sscanf(line, "STATS %d %d %d %d", &totalEntered_, &totalExited_,
                        &totalRevenueFen_, &totalRelocated_);
            continue;
        }
        if (std::strncmp(line, "GROUND_BEGIN", 12) == 0) {
            section = GROUND;
            continue;
        }
        if (std::strcmp(line, "GROUND_END") == 0) {
            section = NONE;
            continue;
        }
        if (std::strncmp(line, "UNDERGROUND_BEGIN", 17) == 0) {
            section = UNDERGROUND;
            continue;
        }
        if (std::strcmp(line, "UNDERGROUND_END") == 0) {
            section = NONE;
            continue;
        }
        if (std::strncmp(line, "WAITING_BEGIN", 13) == 0) {
            section = WAITING;
            continue;
        }
        if (std::strcmp(line, "WAITING_END") == 0) {
            section = NONE;
            continue;
        }

        if (section == GROUND) {
            Vehicle vehicle;
            char plate[kMaxPlateLength];
            int read = std::sscanf(line, "%15s %c %d %d %d", plate, &vehicle.gate,
                                   &vehicle.slotId, &vehicle.requestMinute,
                                   &vehicle.entryMinute);
            if (read == 5) {
                copyText(vehicle.plate, kMaxPlateLength, plate);
                vehicle.level = 'G';
                if ((vehicle.gate == 'N' &&
                     vehicle.slotId >= 1 &&
                     vehicle.slotId <= config_.northGroundCapacity &&
                     !northSlots_[vehicle.slotId - 1]) ||
                    (vehicle.gate == 'S' &&
                     vehicle.slotId >= 1 &&
                     vehicle.slotId <= config_.southGroundCapacity &&
                     !southSlots_[vehicle.slotId - 1])) {
                    if (ground_.insert(vehicle)) {
                        if (vehicle.gate == 'N') {
                            northSlots_[vehicle.slotId - 1] = true;
                        } else {
                            southSlots_[vehicle.slotId - 1] = true;
                        }
                        ++loadedGround;
                    }
                }
            }
            continue;
        }

        if (section == UNDERGROUND) {
            Vehicle vehicle;
            char plate[kMaxPlateLength];
            int read = std::sscanf(line, "%15s %d %d", plate, &vehicle.requestMinute,
                                   &vehicle.entryMinute);
            if (read == 3) {
                copyText(vehicle.plate, kMaxPlateLength, plate);
                vehicle.gate = 'U';
                vehicle.level = 'U';
                if (underground_.push(vehicle)) {
                    ++loadedUnderground;
                }
            }
            continue;
        }

        if (section == WAITING) {
            char gate = '\0';
            char plate[kMaxPlateLength];
            int requestMinute = 0;
            if (std::sscanf(line, "%c %15s %d", &gate, plate, &requestMinute) == 3 &&
                isValidGate(gate)) {
                Vehicle vehicle;
                copyText(vehicle.plate, kMaxPlateLength, plate);
                vehicle.gate = gate;
                vehicle.level = 'W';
                vehicle.requestMinute = requestMinute;
                if (laneForGate(gate).enqueue(vehicle)) {
                    ++loadedWaiting;
                }
            }
        }
    }

    std::snprintf(error, errorSize,
                  "载入完成：地上 %d 辆，地下 %d 辆，等待 %d 辆。",
                  loadedGround, loadedUnderground, loadedWaiting);
    return loadedGround + loadedUnderground + loadedWaiting > 0;
}

// 可视化导出只读取当前状态，不修改业务数据。
// 生成的 CSS 和 HTML 全部写在同一个文件中，因此不需要服务器或外部图片。
bool ParkingLotSystem::exportDashboard(const char* fileName) const {
    std::ofstream out(fileName);
    if (!out) {
        return false;
    }

    char clockText[16];
    formatClock(clock_, clockText, 16);
    out << "<!doctype html><html lang=\"zh-CN\"><head><meta charset=\"utf-8\">"
        << "<meta name=\"viewport\" content=\"width=device-width,initial-scale=1\">"
        << "<title>A-1 停车场上层看板</title><style>"
        << ":root{--bg:#0b1421;--panel:#122238;--panel2:#172b45;--line:#29445f;"
        << "--text:#eef7ff;--muted:#95abc2;--green:#2dd4bf;--amber:#f6c453;"
        << "--blue:#67a9ff;--red:#fb7185;--shadow:0 18px 45px rgba(0,0,0,.28)}"
        << "*{box-sizing:border-box}body{margin:0;background:radial-gradient(circle at 90% 0%,#17365a 0,transparent 32%),var(--bg);"
        << "color:var(--text);font-family:'Microsoft YaHei','PingFang SC',sans-serif;min-height:100vh}"
        << "main{max-width:1320px;margin:0 auto;padding:32px 24px 48px}"
        << ".top{display:flex;justify-content:space-between;gap:24px;align-items:flex-end;margin-bottom:24px}"
        << "h1{font-size:30px;margin:0 0 6px;letter-spacing:.02em}.sub{color:var(--muted);font-size:14px}"
        << ".clock{font-size:20px;font-weight:700;color:var(--green);white-space:nowrap}"
        << ".stats{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:14px;margin-bottom:18px}"
        << ".stat{background:linear-gradient(150deg,var(--panel2),var(--panel));border:1px solid var(--line);"
        << "border-radius:12px;padding:18px;box-shadow:var(--shadow)}"
        << ".stat span{display:block;color:var(--muted);font-size:13px;margin-bottom:8px}"
        << ".stat strong{font-size:30px;line-height:1}.stat small{color:var(--muted)}"
        << ".layout{display:grid;grid-template-columns:1.15fr .85fr;gap:18px}"
        << ".panel{background:var(--panel);border:1px solid var(--line);border-radius:12px;padding:20px;margin-bottom:18px}"
        << ".panel h2{font-size:18px;margin:0 0 14px}.panel-head{display:flex;align-items:center;justify-content:space-between;margin-bottom:14px}"
        << ".badge{border-radius:999px;padding:5px 10px;background:#1c3852;color:var(--blue);font-size:12px}"
        << ".slots{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:10px}"
        << ".slot{min-height:74px;border-radius:10px;border:1px dashed #35526f;padding:10px;background:#0e1b2b}"
        << ".slot.occupied{border-style:solid;border-color:#286f68;background:#103a36}"
        << ".slot b{display:block;font-size:13px;margin-bottom:7px}.slot span{font-size:12px;color:var(--muted)}"
        << ".vehicle-list{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:10px}"
        << ".vehicle-card{border-left:3px solid var(--amber);background:#172237;border-radius:8px;padding:11px 12px}"
        << ".vehicle-card strong{display:block;margin-bottom:4px}.vehicle-card span,.vehicle-card small{display:block;color:var(--muted);font-size:12px}"
        << ".queue-block{border:1px solid var(--line);border-radius:10px;padding:14px;margin-bottom:12px;background:#0f1d2f}"
        << ".queue-title{display:flex;justify-content:space-between;margin-bottom:12px}.queue-title span{color:var(--amber)}"
        << ".queue-line{display:flex;gap:8px;align-items:center;flex-wrap:wrap}.queue-car{background:#243a52;padding:8px 10px;border-radius:8px;min-width:100px}"
        << ".queue-car b,.queue-car small{display:block}.queue-car small{color:var(--muted);font-size:11px}.queue-arrow{color:var(--green)}"
        << ".stack-list{display:flex;flex-direction:column;gap:7px}.stack-head,.stack-tail{text-align:center;color:var(--muted);font-size:12px;padding:5px}"
        << ".stack-car{display:flex;justify-content:space-between;background:#18314b;border-left:3px solid var(--blue);padding:10px 12px;border-radius:7px}"
        << ".stack-car small{color:var(--muted)}.empty{color:var(--muted);font-size:13px;margin:0}.foot{color:var(--muted);font-size:12px;text-align:center;margin-top:24px}"
        << "@media(max-width:900px){.stats{grid-template-columns:repeat(2,1fr)}.layout{grid-template-columns:1fr}.vehicle-list{grid-template-columns:1fr}}"
        << "@media(max-width:560px){main{padding:20px 14px}.top{display:block}.clock{margin-top:10px}.stats{grid-template-columns:1fr 1fr}.slots{grid-template-columns:repeat(2,1fr)}}"
        << "</style></head><body><main>";

    out << "<header class=\"top\"><div><h1>立体化停车场管理看板</h1>"
        << "<div class=\"sub\">地上优先 · 尽头式地下车道 · 入口等待队列</div></div>"
        << "<div class=\"clock\">" << clockText << "</div></header>";

    out << "<section class=\"stats\">"
        << "<div class=\"stat\"><span>地上车辆</span><strong>" << groundNorthCount() + groundSouthCount()
        << "</strong><small> / " << config_.northGroundCapacity + config_.southGroundCapacity << "</small></div>"
        << "<div class=\"stat\"><span>地下车辆</span><strong>" << undergroundCount()
        << "</strong><small> / " << config_.undergroundCapacity << "</small></div>"
        << "<div class=\"stat\"><span>等待车辆</span><strong>" << waitingCount()
        << "</strong><small> 人</small></div>"
        << "<div class=\"stat\"><span>累计收入</span><strong>"
        << std::fixed << std::setprecision(2) << totalRevenueFen_ / 100.0
        << "</strong><small> 元</small></div></section>";

    out << "<div class=\"layout\"><div>";
    out << "<section class=\"panel\"><div class=\"panel-head\"><h2>地上车位</h2>"
        << "<span class=\"badge\">有序表维护</span></div><div class=\"slots\">";

    for (int i = 0; i < config_.northGroundCapacity; ++i) {
        const Vehicle* vehicle = ground_.findBySlot('N', i + 1);
        out << "<div class=\"slot" << (northSlots_[i] ? " occupied" : "") << "\"><b>N"
            << (i + 1) << " " << (northSlots_[i] && vehicle != nullptr ? vehicle->plate : "空闲") << "</b><span>"
            << (northSlots_[i] && vehicle != nullptr
                    ? (clock_ - vehicle->entryMinute > 0 ? "使用中" : "刚入场")
                    : "可停放")
            << "</span></div>";
    }
    for (int i = 0; i < config_.southGroundCapacity; ++i) {
        const Vehicle* vehicle = ground_.findBySlot('S', i + 1);
        out << "<div class=\"slot" << (southSlots_[i] ? " occupied" : "") << "\"><b>S"
            << (i + 1) << " " << (southSlots_[i] && vehicle != nullptr ? vehicle->plate : "空闲") << "</b><span>"
            << (southSlots_[i] && vehicle != nullptr
                    ? (clock_ - vehicle->entryMinute > 0 ? "使用中" : "刚入场")
                    : "可停放")
            << "</span></div>";
    }
    out << "</div></section>";

    out << "<section class=\"panel\"><div class=\"panel-head\"><h2>入口等待通道</h2>"
        << "<span class=\"badge\">先到先服务</span></div>";
    northLane_.writeHtml(out, clock_);
    southLane_.writeHtml(out, clock_);
    out << "</section></div><div>";

    out << "<section class=\"panel\"><div class=\"panel-head\"><h2>地下尽头式单车道</h2>"
        << "<span class=\"badge\">辅助栈模拟临时调车</span></div>";
    underground_.writeHtml(out);
    out << "</section>";

    out << "<section class=\"panel\"><div class=\"panel-head\"><h2>地上车辆索引</h2>"
        << "<span class=\"badge\">" << ground_.size() << " 辆</span></div>";
    ground_.writeHtmlCards(out);
    out << "</section></div></div>";

    out << "<section class=\"panel\"><div class=\"panel-head\"><h2>运行摘要</h2>"
        << "<span class=\"badge\">累计入场 " << totalEntered_ << "</span></div>"
        << "<p class=\"sub\">累计离场 " << totalExited_ << " 辆 · 地下辅助栈移动 "
        << totalRelocated_ << " 次 · 免费 " << config_.freeMinutes
        << " 分钟 · 地上 " << config_.groundHourlyFeeFen / 100.0
        << " 元/小时 · 地下 " << config_.undergroundHourlyFeeFen / 100.0 << " 元/小时</p></section>";
    out << "<div class=\"foot\">由 A1_ParkingManagement 生成 · 静态看板可直接用于答辩展示</div>"
        << "</main></body></html>";
    return true;
}

// 控制台布局主要给命令行版本使用；GUI 会调用各成员的 writeHtml()。
void ParkingLotSystem::display(std::ostream& out) const {
    char clockText[16];
    formatClock(clock_, clockText, 16);
    out << "\n==================== 停车场实时状态 ====================\n";
    out << "虚拟时间: " << clockText
        << " | 地上北区: " << groundNorthCount() << "/" << config_.northGroundCapacity
        << " | 地上南区: " << groundSouthCount() << "/" << config_.southGroundCapacity
        << " | 地下: " << undergroundCount() << "/" << underground_.capacity() << "\n";
    out << "北区车位: [";
    for (int i = 0; i < config_.northGroundCapacity; ++i) {
        out << (northSlots_[i] ? '#' : '.');
    }
    out << "]\n南区车位: [";
    for (int i = 0; i < config_.southGroundCapacity; ++i) {
        out << (southSlots_[i] ? '#' : '.');
    }
    out << "]\n";
    out << "地上有序表（按车牌升序）: ";
    if (ground_.empty()) {
        out << "空";
    } else {
        ground_.print(out);
    }
    out << '\n';
    northLane_.print(out, clock_);
    out << '\n';
    southLane_.print(out, clock_);
    out << "\n地下尽头式单车道（出口方向在上方）: ";
    if (underground_.empty()) {
        out << "空";
    } else {
        underground_.printTopToBottom(out);
    }
    out << "\n==========================================================\n";
}

// 统计输出只做格式转换，不重新扫描或修改车辆结构。
void ParkingLotSystem::displayStatistics(std::ostream& out) const {
    out << "\n==================== 运行统计 ====================\n";
    out << "累计入场: " << totalEntered_ << " 辆\n";
    out << "累计离场: " << totalExited_ << " 辆\n";
    out << "当前地上: " << groundNorthCount() + groundSouthCount() << " 辆\n";
    out << "当前地下: " << undergroundCount() << " 辆\n";
    out << "当前等待: " << waitingCount() << " 辆\n";
    out << "地下车辆临时移出次数: " << totalRelocated_ << "\n";
    out << "累计收入: " << std::fixed << std::setprecision(2)
        << totalRevenueFen_ / 100.0 << " 元\n";
    out << "计费规则: 免费 " << feePolicy_.freeMinutes() << " 分钟；地上 "
        << feePolicy_.hourlyRateFen('G') / 100.0 << " 元/小时；地下 "
        << feePolicy_.hourlyRateFen('U') / 100.0 << " 元/小时。\n";
    out << "==================================================\n";
}

// 以下四个计数函数是界面和测试使用的只读查询接口。
int ParkingLotSystem::groundNorthCount() const {
    int count = 0;
    for (int i = 0; i < config_.northGroundCapacity; ++i) {
        if (northSlots_[i]) {
            ++count;
        }
    }
    return count;
}

int ParkingLotSystem::groundSouthCount() const {
    int count = 0;
    for (int i = 0; i < config_.southGroundCapacity; ++i) {
        if (southSlots_[i]) {
            ++count;
        }
    }
    return count;
}

int ParkingLotSystem::undergroundCount() const {
    return underground_.size();
}

// 等待车辆总数等于北入口和南入口等待队列长度之和。
int ParkingLotSystem::waitingCount() const {
    return northLane_.size() + southLane_.size();
}

int ParkingLotSystem::totalEntered() const {
    return totalEntered_;
}

int ParkingLotSystem::totalExited() const {
    return totalExited_;
}

int ParkingLotSystem::totalRevenueFen() const {
    return totalRevenueFen_;
}

int ParkingLotSystem::totalRelocated() const {
    return totalRelocated_;
}

// 演示数据按容量动态生成：
// 先把南北地上填满，再填地下，最后让两辆车进入等待通道。
// 这样一打开界面就能同时观察到三种数据结构。
void ParkingLotSystem::seedDemoData() {
    reset();
    char plate[kMaxPlateLength];
    int arrival = 8 * 60 + 5;

    // 先填满南北两个地上区域，再填地下，最后让两辆车进入等待通道。
    const int groundTotal = config_.northGroundCapacity + config_.southGroundCapacity;
    for (int i = 0; i < groundTotal; ++i) {
        std::snprintf(plate, kMaxPlateLength, "DEMO%03d", i + 1);
        enterVehicle(plate, i % 2 == 0 ? 'N' : 'S', arrival, nullptr, 0);
        arrival += 2;
    }
    for (int i = 0; i < config_.undergroundCapacity; ++i) {
        std::snprintf(plate, kMaxPlateLength, "DEMO%03d", groundTotal + i + 1);
        enterVehicle(plate, i % 2 == 0 ? 'N' : 'S', arrival, nullptr, 0);
        arrival += 2;
    }
    for (int i = 0; i < 2; ++i) {
        std::snprintf(plate, kMaxPlateLength, "WAIT%03d", i + 1);
        enterVehicle(plate, i == 0 ? 'N' : 'S', arrival, nullptr, 0);
        arrival += 2;
    }
    clock_ = 10 * 60 + 30;
}

}  // namespace parking

