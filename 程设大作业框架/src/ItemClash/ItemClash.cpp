// ItemClash.cpp : 定义应用程序的入口点。
//

#include "ItemClash.h"
using namespace std;

void LoadGameBitmaps(HINSTANCE hInstance);
void InitSeasonBlockBitmaps(HWND hWnd);
void CreateDeathSilhouettes(HWND hWnd);                 // 生成春、夏、秋、冬四套地图图块
void ShowTitleButtons();                                  // 标题界面-显示游戏标题和开始按钮
void ShowHelpButtons();                                   // 帮助界面-显示易于理解的游戏玩法/教程，有返回标题界面按钮
void OpenPauseMenu(HWND hWnd);
void ClosePauseMenu(HWND hWnd);                            // 暂停界面-暂停对局，停止音乐，显示继续、重开、回标题
void ShowResultButtons();                                 // 结算界面-显示玩家胜利或者失败的弹窗或界面
bool Collision_detection(HWND hWnd, Unit* unit);          // 游戏主界面-利用砖块设计基础地图、实现边界道具碰撞检测

void SpawnBattleUnits(int stageID);                       //   玩家初始化-主角/AI人物生成-初始化玩家和AI的人物属性
void DrawExtraDuoRoles(HDC hdc_memBuffer, HDC hdc_loadBmp); // 玩家初始化-双人第3、第4个角色的绘制
void BasicMove(HWND hWnd);                                //   基本移动-单人模式方向键移动，双人玩家1用 WASD、玩家2用方向键（可自己定义）

void PlayMenuBgm();                                       // 音乐交互-标题界面循环播放背景音乐
void PlayBattleBgm();                                     // 音乐交互-进入对局后循环播放对局音乐
void StopBattleBgm();                                     // 音乐交互-暂停时停止对局音乐
void ResumeBattleBgm();                                   // 音乐交互-继续游戏时接着播放
void CloseBattleBgm();                                    // 音乐交互-离开对局时关闭对局音乐

void PlaceBubbleByKey(HWND hWnd, WPARAM key);             // 玩家交互-双人模式空格放玩家1的泡泡，回车放玩家2的泡泡
void ApplyBlastHit(Unit* unit, bool inFlame);
bool HasEscapeAfterBomb(Unit* unit, int range);
void SettleMatch(HWND hWnd);
void PlayExplosionSound();
void PlayDeathSound();
void PlayVictorySound();
void PlayDefeatSound();             // 玩家交互-玩家/AI被泡泡炸到则扣血，血量为 0 则死亡

// 体验打磨音效（全部由代码在内存中合成 WAV）
void PlayPlaceSound();
void PlayPickupSound();
void PlayHurtSound();
void PlayShieldSound();
void PlayShieldBreakSound();
void PlayReviveSound();
void PlayFreezeSound();
void PlayFinalCountdownSound();

void BasicAttack(HWND hWnd);                              // AI交互-电脑距离够近时放置泡泡
void ComputerMove(HWND hWnd);                             // AI交互-电脑躲开爆炸范围，并朝玩家走近


void ApplySpeedPotion(HWND hWnd, Unit* unit);             // 加速道具交互-拾取加速药水，移速提高约 3 秒
void EndSpeedPotion(Unit* unit);                          // 加速道具交互-加速结束，把提高的移速减回去
void ApplyHeart(Unit* unit);                              // 爱心道具交互-拾取爱心加 1 点血，上限 3
void ApplyAmmoBox(Unit* unit);                            // 泡泡道具交互-可同时放置的泡泡数加 1，上限 3
void ApplyPowerPotion(Unit* unit);                        // 威力道具交互-获得一次加强，下一颗泡泡范围为 2
void SetBubblePower(Unit* unit, Bubble* newBubble);       // 范围道具交互-决定这颗泡泡的爆炸范围，有加强次数就消耗一次
void ApplyRevivePotion(Unit* unit);                       // 复活徽章：获得一次免死机会
void ApplyShieldPotion(Unit* unit);                       // 护盾药水：抵挡一次爆炸伤害
void ApplyFreezePotion(Unit* user);                       // 冰冻药水：冻结对方约 2 秒
bool IsUnitFrozen(Unit* unit);
bool IsUnitInvincible(Unit* unit);
int GetUnitBubbleRange(Unit* unit);
HBITMAP CreateItemBitmap(HDC hdc, int kind);
void DrawUnitStatusEffects(HDC hdc, Unit* unit);
void DrawHudStatusBadges(HDC hdc, HDC hdcBmp, Unit* unit, int x, int y, int size);
void FillAlphaRect(HDC hdc, int x, int y, int w, int h, COLORREF color, BYTE alpha);
void DrawCenteredText(HDC hdc, const wchar_t* text, int centerX, int y, int size, COLORREF color);


void StartCountdown(HWND hWnd);                           // 场景交互-开局 90 秒倒计时
void TickCountdown(HWND hWnd);                            // 场景交互-每秒减 1，减到 0 进入超时
void StartBubbleCooldown(HWND hWnd, Unit* unit);          // 场景交互-泡泡没到上限时，约 3 秒后补回一颗
void FinishBubbleCooldown(Unit* unit);                    // 场景交互-冷却结束，补回一颗泡泡

#define MAP_COUNT 4
#define SEASON_COUNT 4
#define FLOOR_VARIANT_COUNT 4
#define SEASON_TILE_COUNT 7

const double BLAST_HIT_HALF_W = 30.0;
const double BLAST_HIT_HALF_H = 30.0;
#define MAX_LOADSTRING 100
#define MAX_ROLE_NUM       5    //最大角色数量（4 个主角 + 小魔鬼）
#define MAX_HEALTH     3    //最大生命值
#define MAX_BOMB       3    //最大弹匣容量
#define TIMER          5001
#define TIMER_SETTLE   5002 //游戏内计时器ID

// 道具编号：0-3 为原有道具，4-6 为新增道具，7 表示无道具
#define ITEM_SPEED     0
#define ITEM_HEART     1
#define ITEM_AMMO      2
#define ITEM_POWER     3
#define ITEM_REVIVE    4
#define ITEM_FREEZE    5
#define ITEM_SHIELD    6
#define ITEM_KIND_COUNT 7
#define ITEM_NONE      7

// 新机制时间参数（毫秒）
#define INVINCIBLE_DURATION_MS 1200
#define REVIVE_INVINCIBLE_MS   1500
#define SHIELD_INVINCIBLE_MS   1000
#define FREEZE_DURATION_MS     2000
#define FINAL_COUNTDOWN_THRESHOLD 30

// 全局变量:
HINSTANCE hInst;								// 当前实例
TCHAR szTitle[MAX_LOADSTRING];					// 标题栏文本
TCHAR szWindowClass[MAX_LOADSTRING];			// 主窗口类名

HBITMAP bmp_Grass;			//背景图像资源
HBITMAP bmp_Beginning;      //开始界面背景图像
HBITMAP bmp_Help_bg;        //帮助界面背景图片
HBITMAP bmp_Tittle;         //游戏标题
HBITMAP bmp_StartButton;	//开始按钮
HBITMAP bmp_HelpButton;     //帮助按钮
HBITMAP bmp_BackButton;     //返回按钮
HBITMAP bmp_SoloButton;     //单人游戏按钮
HBITMAP bmp_DuoButton;      //双人游戏按钮
HBITMAP bmp_ContinueButton; //继续游戏按钮
HBITMAP bmp_RestartButton;  //重新游戏按钮
HBITMAP bmp_HomepageButton; //返回主页按钮
HBITMAP bmp_PlayAgainButton;//再玩一次按钮
HBITMAP bmp_Choose;         //选角色界面背景图像
HBITMAP bmp_ChooseHelp1;    //单人选角帮助
HBITMAP bmp_ChooseHelp2;    //双人选角帮助
HBITMAP bmp_Win;            //胜利图标
HBITMAP bmp_Lose;           //失败图标
HBITMAP bmp_TimeOut;        //时间到图标
HBITMAP bmp_Unit_Rival;
HBITMAP bmp_Unit_Role1;     //角色1
HBITMAP bmp_Unit_Role2;     //角色2
HBITMAP bmp_Unit_Role3;     //角色3
HBITMAP bmp_Unit_Role4;     //角色4
HBITMAP bmp_Arrow;          //选角色箭头
HBITMAP bmp_Arrow2;         //选角色箭头2
HBITMAP bmp_Background;		//生成的背景图像
HBITMAP bmp_Bubble;			//泡泡图像资源（玩家1）
HBITMAP bmp_BubbleP2;		//泡泡图像资源（玩家2/AI）
HBITMAP bmp_block;
HBITMAP bmp_blockSeason[SEASON_COUNT]; // spring/summer/autumn/winter block sheets
int currentSeason = 0;      // 0 spring, 1 summer, 2 autumn, 3 winter
int aiForcedEscapeDir = -1; // straight escape direction chosen before AI bomb placement
bool settlePending = false; // waiting for the death animation before showing result
bool pauseMenuOpen = false; // pause overlay is visible
HBITMAP bmp_explosion;      //爆炸图像
HBITMAP bmp_solo_side_col;  //单人模式侧栏
HBITMAP bmp_duo_side_col;   //双人模式侧栏
HBITMAP bmp_heart;          //血量图像
HBITMAP bmp_bomb;           //炸弹图像
HBITMAP bmp_speedup;        //加速道具
HBITMAP bmp_bomb_enhance;   //加强炸弹道具
HBITMAP bmp_bomb_expansion; //炸弹扩容道具
//记时图像0->9
HBITMAP bmp_0;
HBITMAP bmp_1;
HBITMAP bmp_2;
HBITMAP bmp_3;
HBITMAP bmp_4;
HBITMAP bmp_5;
HBITMAP bmp_6;
HBITMAP bmp_7;
HBITMAP bmp_8;
HBITMAP bmp_9;


Stage* currentStage = NULL; //当前场景状态
vector<Unit*> units;		//单位
vector<HBITMAP> roles;
vector<HBITMAP> whiteRoles;      //五个角色：4 个主角 + 小魔鬼
int pointer[] = {1,0,0,0,0};  //记录选角色时箭头指向的角色
int pointer2[] = {0,1,0,0,0};  //记录玩家2选角色时箭头指向的角色
int pointerAI[] = {0,1,0,0,0}; //单人模式 AI 对手选择（默认第 2 个主角）
int duoRoleNum = 2;          //双人选角页的可选角色数
vector<HBITMAP> items;      //七种道具（加速、回血、弹药匣、威力、复活徽章、冰冻药水、护盾药水）
vector<HBITMAP> nums;       //九个数字
vector<Button*> buttons;	//按钮	
vector<Bubble*> bubbles;	//泡泡
vector<Explosion*> explosions;
vector<BrickBurst*> brickBursts;  //爆炸效果
int next_bubble_timer_id = 1001;		//下一个泡泡的计时器id
int next_explosion_timer_id = 2001;
int next_brick_timer_id = 2501;     //下一个爆炸效果的计时器id
int next_CD_timer_id = 3001;            //下一个炸弹冷却的计时器id
int next_speedup_timer_id = 4001;       //下一个加速计时器id

//计时器只通过 id 找回对应单位，避免用 id 奇偶猜测是玩家1还是玩家2
struct TimerBind
{
	int timerId;
	Unit* unit;
};
vector<TimerBind> cdTimers;
vector<TimerBind> speedTimers;
int matchWinner = -1;                   //双人胜者：0 玩家1，1 玩家2，-1 尚无胜者

bool keyUpDown = false;
bool keyDownDown = false;
bool keyLeftDown = false;
bool keyRightDown = false;
bool keyADown = false;
bool keyDDown = false;
bool keyWDown = false;
bool keySDown = false;
bool P1done = false;   //记录玩家1是否确认选定角色
bool P2done = false;   //记录玩家2是否确认选定角色
int count_down = 90;   //游戏内倒计时


//帧
int FRAMES_HOLD[] = { 0 };
int FRAMES_HOLD_COUNT = sizeof(FRAMES_HOLD) / sizeof(int);
int FRAMES_WALK[] = { 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, };
int FRAMES_WALK_COUNT = sizeof(FRAMES_WALK) / sizeof(int);
int FRAMES_BUBBLE[] = { 0,0,0,0,0,0,1,1,1,1,1,1,2,2,2,2,2,2,3,3,3,3,3,3,4,4,4,4,4,4,5,5,5,5,5,5, };
int FRAMES_BUBBLE_COUNT = sizeof(FRAMES_BUBBLE) / sizeof(int);

//地图编辑 0-3：空地、可破坏砖块、墙、柱子
int map[][12] = {
	{0,0,0,0,0,0,0,0,0,0,0,0},
	{0,0,0,0,0,0,0,0,0,0,0,0},
	{0,0,0,0,0,0,0,0,0,0,0,0},
	{0,0,0,0,0,0,0,0,0,0,0,0},
	{0,0,0,0,0,0,0,0,0,0,0,0},
	{0,0,0,0,0,0,0,0,0,0,0,0},
	{0,0,0,0,0,0,0,0,0,0,0,0},
	{0,0,0,0,0,0,0,0,0,0,0,0},
	{0,0,0,0,0,0,0,0,0,0,0,0},
	{0,0,0,0,0,0,0,0,0,0,0,0},
	{0,0,0,0,0,0,0,0,0,0,0,0},
	{0,0,0,0,0,0,0,0,0,0,0,0},
};
//初始地图
int mapTemplates[MAP_COUNT][12][12] = {
	// Map 1: spring garden (38 breakable bricks, mixed trees and fixed blocks)
	{
		{2,2,2,2,2,2,2,2,2,2,2,2},
		{2,0,0,1,1,0,1,1,0,1,0,2},
		{2,0,0,0,1,0,0,0,0,1,0,2},
		{2,1,1,1,0,2,0,3,1,1,0,2},
		{2,1,0,0,1,0,3,0,2,0,1,2},
		{2,1,0,1,0,0,1,0,0,1,0,2},
		{2,0,1,0,0,1,0,0,1,0,1,2},
		{2,1,0,2,0,3,0,1,0,0,1,2},
		{2,0,1,1,3,0,2,0,1,1,1,2},
		{2,0,1,0,0,0,0,1,0,0,0,2},
		{2,0,1,0,1,1,0,1,1,0,0,2},
		{2,2,2,2,2,2,2,2,2,2,2,2}
	},

	// Map 2: summer beach (38 breakable bricks, mixed trees and fixed blocks)
	{
		{2,2,2,2,2,2,2,2,2,2,2,2},
		{2,1,0,1,1,0,0,1,1,0,1,2},
		{2,0,0,1,0,3,0,2,0,0,0,2},
		{2,1,1,1,0,0,1,0,1,1,1,2},
		{2,0,0,0,2,0,1,0,3,0,0,2},
		{2,2,0,1,1,0,0,1,1,0,3,2},
		{2,3,0,1,1,0,0,1,1,0,2,2},
		{2,0,0,3,0,1,0,2,0,0,0,2},
		{2,1,1,1,0,1,0,0,1,1,1,2},
		{2,0,0,0,2,0,3,0,1,0,0,2},
		{2,1,0,1,1,0,0,1,1,0,1,2},
		{2,2,2,2,2,2,2,2,2,2,2,2}
	},

	// Map 3: autumn forest (44 breakable bricks, mixed trees and fixed blocks)
	{
		{2,2,2,2,2,2,2,2,2,2,2,2},
		{2,1,1,0,1,2,1,1,0,1,1,2},
		{2,0,0,0,1,0,3,0,1,0,0,2},
		{2,0,0,1,1,0,0,1,1,0,1,2},
		{2,1,1,0,2,0,1,0,0,1,3,2},
		{2,0,1,1,0,3,0,2,0,1,1,2},
		{2,1,1,0,2,0,3,0,1,1,0,2},
		{2,3,1,0,0,1,0,2,0,1,1,2},
		{2,1,0,1,1,0,0,1,1,0,0,2},
		{2,0,0,1,0,3,0,1,0,0,0,2},
		{2,1,1,0,1,1,2,1,0,1,1,2},
		{2,2,2,2,2,2,2,2,2,2,2,2}
	},

	// Map 4: winter snowfield (36 breakable bricks, mixed trees and fixed blocks)
	{
		{2,2,2,2,2,2,2,2,2,2,2,2},
		{2,0,1,1,0,1,1,0,1,1,0,2},
		{2,0,0,0,0,0,2,0,3,0,0,2},
		{2,1,1,1,0,1,1,0,1,1,1,2},
		{2,1,1,0,0,3,0,2,0,0,1,2},
		{2,0,1,0,2,0,0,0,0,3,0,2},
		{2,0,3,0,0,0,0,2,0,1,0,2},
		{2,1,0,0,2,0,3,0,0,1,1,2},
		{2,1,1,1,0,1,1,0,1,1,1,2},
		{2,0,0,3,0,2,0,0,0,0,0,2},
		{2,0,1,1,0,1,1,0,1,1,0,2},
		{2,2,2,2,2,2,2,2,2,2,2,2}
	}
};
//道具数组：0 加速、1 回血、2 弹药匣、3 威力、4 复活徽章、5 冰冻药水、6 护盾药水、7 无道具
int item[][12] = {
	{ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE},
	{ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE},
	{ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE},
	{ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE},
	{ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE},
	{ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE},
	{ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE},
	{ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE},
	{ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE},
	{ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE},
	{ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE},
	{ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE,ITEM_NONE},
};






// 此代码模块中包含的函数的前向声明:
ATOM				MyRegisterClass(HINSTANCE hInstance);
BOOL				InitInstance(HINSTANCE, int);
LRESULT CALLBACK	WndProc(HWND, UINT, WPARAM, LPARAM);

int APIENTRY _tWinMain(_In_ HINSTANCE hInstance,
                     _In_opt_ HINSTANCE hPrevInstance,
                     _In_ LPTSTR    lpCmdLine,
                     _In_ int       nCmdShow)
{
	UNREFERENCED_PARAMETER(hPrevInstance);
	UNREFERENCED_PARAMETER(lpCmdLine);

 	// TODO: 在此放置代码。
	MSG msg;
	HACCEL hAccelTable;

	// 初始化全局字符串
	LoadString(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
	LoadString(hInstance, IDC_ITEMCLASH, szWindowClass, MAX_LOADSTRING);
	MyRegisterClass(hInstance);

	// 执行应用程序初始化:
	if (!InitInstance (hInstance, nCmdShow))
	{
		return FALSE;
	}

	hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_ITEMCLASH));

	// 主消息循环:
	while (GetMessage(&msg, NULL, 0, 0))
	{
		if (!TranslateAccelerator(msg.hwnd, hAccelTable, &msg))
		{
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}
	}

	return (int) msg.wParam;
}



//
//  函数: MyRegisterClass()
//
//  目的: 注册窗口类。
//
ATOM MyRegisterClass(HINSTANCE hInstance)
{
	WNDCLASSEX wcex;

    wcex.cbSize = sizeof(WNDCLASSEX);

    wcex.style          = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc    = WndProc;
    wcex.cbClsExtra     = 0;
    wcex.cbWndExtra     = 0;
    wcex.hInstance      = hInstance;
    wcex.hIcon          = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_TITLEBAR));
    wcex.hCursor        = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground  = (HBRUSH)(COLOR_WINDOW+1);
    wcex.lpszMenuName   = MAKEINTRESOURCEW(IDC_ITEMCLASH);
    wcex.lpszClassName  = szWindowClass;
    wcex.hIconSm        = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_TITLEBAR));

	return RegisterClassEx(&wcex);
}

//
//   函数: InitInstance(HINSTANCE, int)
//
//   目的: 保存实例句柄并创建主窗口
//
//   注释:
//
//        在此函数中，我们在全局变量中保存实例句柄并
//        创建和显示主程序窗口。
//
BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
   HWND hWnd;

   hInst = hInstance; // 将实例句柄存储在全局变量中

   DWORD windowStyle = WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX;
   RECT windowRect = { 0, 0, WINDOW_WIDTH, WINDOW_HEIGHT };
   AdjustWindowRect(&windowRect, windowStyle, FALSE);
   hWnd = CreateWindowW(szWindowClass, szTitle, windowStyle,
	   CW_USEDEFAULT,
	   CW_USEDEFAULT,
	   windowRect.right - windowRect.left,
	   windowRect.bottom - windowRect.top,
	   nullptr, nullptr, hInstance, nullptr);

   if (!hWnd)
   {
      return FALSE;
   }

   ShowWindow(hWnd, nCmdShow);
   UpdateWindow(hWnd);

   return TRUE;
}

//
//  函数: WndProc(HWND, UINT, WPARAM, LPARAM)
//
//  目的: 处理主窗口的消息。
//
//  WM_COMMAND	- 处理应用程序菜单
//  WM_PAINT	- 绘制主窗口
//  WM_DESTROY	- 发送退出消息并返回
//
//
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_CREATE:
        // 初始化游戏窗体
        InitGame(hWnd, wParam, lParam);
        break;
    case WM_KEYDOWN:
        // 键盘按下事件
        KeyDown(hWnd, wParam, lParam);
        break;
    case WM_KEYUP:
        // 键盘松开事件
        KeyUp(hWnd, wParam, lParam);
        break;
    case WM_LBUTTONDOWN:
        // 鼠标左键按下事件
        LButtonDown(hWnd, wParam, lParam);
        break;
    case WM_TIMER:
        // 定时器事件
        if (settlePending && wParam == TIMER_SETTLE)
        {
            settlePending = false;
            KillTimer(hWnd, TIMER_SETTLE);
            SettleMatch(hWnd);
        }
        else if (currentStage != NULL && currentStage->timerOn)
        {
            TimerUpdate(hWnd, wParam, lParam);
        }
        break;
    case WM_PAINT:
        // 绘图
        Paint(hWnd);
        break;
    case WM_DESTROY:
        PostQuitMessage(0);
        break;
    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}


// 初始化游戏窗体函数
// 新增道具图标：32x32 像素画，2x2 放大到 64x64，与现有像素风道具保持一致
static const char* ICON_REVIVE_ROWS[32] = {
    ".............000000.............",
    "............01111120............",
    "............01000020............",
    "............01000020............",
    "............02222220............",
    "............000030000...........",
    "..........0044444444400.........",
    ".........034455555554430........",
    "........04466565656555440.......",
    ".......0366755888885555540......",
    "......046675888888899555540.....",
    ".....0436758888AAA9999555340....",
    ".....04665888ABBBCDE99955540....",
    "....04457888AABBBCEEE99955440...",
    "....0465688AFABBBCDEDE9955540...",
    "....0455788EEEBBBCEEEE9995540...",
    "....046588DBBBBBBBBBBBD995G40...",
    "...0445588EBBBBBBBBBBBE9955440..",
    "....046588DBBBBBBBBBBBD995G40...",
    "....0455889CCCCCCCCCCC9995540...",
    "....0465599HIHBBBCIHIH99G5G40...",
    "....04455999HHBBBCHHH99955440...",
    ".....04555999HBBBCIH9995GG40....",
    ".....0445559999HHH999955G440....",
    "......0455559999999995GGG40.....",
    ".......045555599999555GG40......",
    "........04455555G5G5GG440.......",
    ".........044455555554440........",
    "..........0044444444400.........",
    "............000040000...........",
    "................0...............",
    "................................",
};
static const unsigned int ICON_REVIVE_PALETTE[19] = {
    0x00362008, 0x00FFE88A, 0x00985E16, 0x00FFF4A8, 0x00D69A24, 0x00E2A42A, 0x00FFE068, 0x00FFF8BE,
    0x00BC7E1C, 0x00663E0E, 0x0054C880, 0x00FFFADC, 0x00D4EEBE, 0x00258A53, 0x002CA060, 0x003FA468,
    0x008E5812, 0x001C7044, 0x00247E4D,
};

static const char* ICON_FREEZE_ROWS[32] = {
    "................................",
    "............00000000............",
    "...........0111112220...........",
    "...........0133332220...........",
    "...........0133332220...........",
    "...........0222222220...........",
    "...........4444444444...........",
    "...........0567777650...........",
    "...........0567777650...........",
    "..........005888888800..........",
    ".........09999999999990.........",
    "........0A8BCCCCCCCCCC80........",
    ".......0AABCCDDDDDDDCCC80.......",
    ".......0AEEEEEEEDDDDDDCC80......",
    "......08CBFFFFFFEEEEEEFFC80.....",
    "......0AGGGGGGGGHFFFFFFFF80.....",
    ".....08AIIIIIIIJHJGGGGGGGC80....",
    ".....08CIIIIIIIIHIIIIIIIIC80....",
    ".....08IIIIIHIIIHIIIHIIIII80....",
    ".....08IIIIIIIHIHIHIIIIIII80....",
    ".....08IGGIIGGIIHGIIGGIKLL80....",
    ".....08CMMMMMMHMHMHMMMMNNC80....",
    ".....08COPOPHPOPHPOPHPOQRC80....",
    "......08SSSSSSSSHSSSSSSTT80.....",
    "......08CUVUVUVJHJVUVUVWC80.....",
    ".......08CXXXXXXHXXXXXXC80......",
    "........08CYYYYYYYYYYYC80.......",
    ".........08CYYYYYYYYYC80........",
    "..........0888CZZZC8880.........",
    "...........00888888800..........",
    ".............0000000............",
    "................................",
};
static const unsigned int ICON_FREEZE_PALETTE[36] = {
    0x00121C30, 0x00F4CA6E, 0x00945C1C, 0x00CD8C34, 0x006A3E10, 0x00EBF8FF, 0x0080B6D6, 0x00B9DDF0,
    0x0068A4C8, 0x0041708F, 0x00F8FDFF, 0x00DEF7FF, 0x0096CFE8, 0x00CBE9F5, 0x00E0FAFF, 0x00C4F4FF,
    0x0080E2FC, 0x00F6FDFF, 0x00309CE6, 0x00BCF0FF, 0x001E67B2, 0x004287BC, 0x002C92DE, 0x001C63AE,
    0x003494DA, 0x002786D4, 0x001A5DAA, 0x002064AC, 0x00227ACA, 0x001858A5, 0x001D6EC1, 0x002C7FCA,
    0x001552A1, 0x001862B7, 0x00165CB2, 0x00134E9F,
};

static const char* ICON_SHIELD_ROWS[32] = {
    ".............000000.............",
    "............01111120............",
    "............01333320............",
    "............01333320............",
    "...........0455555540...........",
    "...........0455555540...........",
    "...........0455665540...........",
    ".........00066666666000.........",
    "......00066666777766899000......",
    ".....066666777AAAA777999990.....",
    "....06667777BBCCCCBB77779990....",
    "....06677DDBBBBBBBBBBBB77990....",
    "....0887EEEFFFFGGFFFFFFF7990....",
    "....0887EHHFFFGIJGFFFFFF7990....",
    ".....087KHHFLFGIJGLFLFLF790.....",
    ".....087EEGHGGGIJGGGGGFF790.....",
    ".....087KGJJHJJJJJJJJJGF790.....",
    ".....087EEGGJJJJJJJJGGMM790.....",
    ".....0887NOPGJJJJJJGQPR7990.....",
    "......097SSTGJJJJJJGTTU790......",
    "......0997VWGJJJJJJGXW7990......",
    ".......097YZGJJGGJaGZZ790.......",
    ".......0997bGJGbcGaGc7990.......",
    "........0977dGddddGd7790........",
    ".........0997dddddd7990.........",
    "..........0997dddd7990..........",
    "...........0997dd7990...........",
    "............09977990............",
    ".............099990.............",
    "..............0990..............",
    "...............00...............",
    "................................",
};
static const unsigned int ICON_SHIELD_PALETTE[40] = {
    0x00261C0C, 0x00F8D070, 0x00945A1A, 0x00D08C32, 0x00EEFAFF, 0x00B4DCF2, 0x00FFE784, 0x005C380C,
    0x00FFD65C, 0x00A86616, 0x00DCF8FF, 0x0099E9FD, 0x0092E4FC, 0x00C1F2FE, 0x008CCBF3, 0x002492E4,
    0x0076480E, 0x00F6FDFF, 0x00FFF6B2, 0x00FFE06C, 0x00AFEEFE, 0x0070E0FC, 0x001869B8, 0x008BC6EE,
    0x008FCBF0, 0x002187DA, 0x002A92DE, 0x001C69B5, 0x008AC2EA, 0x001E7DD1, 0x00155EAD, 0x008DC3E8,
    0x001B72C7, 0x00257FCD, 0x0087B8E1, 0x001867BD, 0x00D69424, 0x00155DB4, 0x00206DBD, 0x001252AA,
};


int DecodeItemPaletteIndex(char c)
{
	if (c >= '0' && c <= '9') return c - '0';
	if (c >= 'A' && c <= 'Z') return c - 'A' + 10;
	if (c >= 'a' && c <= 'z') return c - 'a' + 36;
	return -1;
}

HBITMAP CreateItemBitmap(HDC hdc, int kind)
{
	if (hdc == NULL) return NULL;

	const char* const* rows = NULL;
	const unsigned int* palette = NULL;
	int paletteCount = 0;

	if (kind == ITEM_REVIVE)
	{
		rows = ICON_REVIVE_ROWS;
		palette = ICON_REVIVE_PALETTE;
		paletteCount = (int)(sizeof(ICON_REVIVE_PALETTE) / sizeof(ICON_REVIVE_PALETTE[0]));
	}
	else if (kind == ITEM_FREEZE)
	{
		rows = ICON_FREEZE_ROWS;
		palette = ICON_FREEZE_PALETTE;
		paletteCount = (int)(sizeof(ICON_FREEZE_PALETTE) / sizeof(ICON_FREEZE_PALETTE[0]));
	}
	else if (kind == ITEM_SHIELD)
	{
		rows = ICON_SHIELD_ROWS;
		palette = ICON_SHIELD_PALETTE;
		paletteCount = (int)(sizeof(ICON_SHIELD_PALETTE) / sizeof(ICON_SHIELD_PALETTE[0]));
	}
	else
	{
		return NULL;
	}

	BITMAPINFO bi;
	ZeroMemory(&bi, sizeof(bi));
	bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
	bi.bmiHeader.biWidth = ITEM_WIDTH;
	bi.bmiHeader.biHeight = -ITEM_HEIGHT;
	bi.bmiHeader.biPlanes = 1;
	bi.bmiHeader.biBitCount = 32;
	bi.bmiHeader.biCompression = BI_RGB;

	void* bits = NULL;
	HBITMAP bmp = CreateDIBSection(hdc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
	if (bmp == NULL || bits == NULL)
	{
		if (bmp != NULL) DeleteObject(bmp);
		return NULL;
	}

	unsigned int* pixels = (unsigned int*)bits;
	const int pixelCount = ITEM_WIDTH * ITEM_HEIGHT;
	for (int i = 0; i < pixelCount; ++i)
		pixels[i] = 0x00FFFFFF;

	for (int y = 0; y < 32; ++y)
	{
		for (int x = 0; x < 32; ++x)
		{
			char code = rows[y][x];
			if (code == '.') continue;

			int index = DecodeItemPaletteIndex(code);
			if (index < 0 || index >= paletteCount) continue;

			unsigned int color = palette[index];
			int px = x * 2;
			int py = y * 2;
			pixels[(py + 0) * ITEM_WIDTH + px + 0] = color;
			pixels[(py + 0) * ITEM_WIDTH + px + 1] = color;
			pixels[(py + 1) * ITEM_WIDTH + px + 0] = color;
			pixels[(py + 1) * ITEM_WIDTH + px + 1] = color;
		}
	}
	GdiFlush();
	return bmp;
}

void InitGame(HWND hWnd, WPARAM wParam, LPARAM lParam)
{
	//加载图像资源
	LoadGameBitmaps(((LPCREATESTRUCT)lParam)->hInstance);

	roles.push_back(bmp_Unit_Role1);
	roles.push_back(bmp_Unit_Role2);
	roles.push_back(bmp_Unit_Role3);
	roles.push_back(bmp_Unit_Role4);
	roles.push_back(bmp_Unit_Rival);
	CreateDeathSilhouettes(hWnd);
	items.push_back(bmp_speedup);
	items.push_back(bmp_heart);
	items.push_back(bmp_bomb_expansion);
	items.push_back(bmp_bomb_enhance);
	{
		HDC hdcItems = GetDC(hWnd);
		items.push_back(CreateItemBitmap(hdcItems, ITEM_REVIVE));
		items.push_back(CreateItemBitmap(hdcItems, ITEM_FREEZE));
		items.push_back(CreateItemBitmap(hdcItems, ITEM_SHIELD));
		ReleaseDC(hWnd, hdcItems);
	}
	nums.push_back(bmp_0);
	nums.push_back(bmp_1);
	nums.push_back(bmp_2);
	nums.push_back(bmp_3);
	nums.push_back(bmp_4);
	nums.push_back(bmp_5);
	nums.push_back(bmp_6);
	nums.push_back(bmp_7);
	nums.push_back(bmp_8);
	nums.push_back(bmp_9);
	//添加按钮
	//开始游戏按钮
	Button* startButton = CreateButton(BUTTON_STARTGAME, bmp_StartButton, BUTTON_STARTGAME_WIDTH, BUTTON_STARTGAME_HEIGHT,
		(WINDOW_WIDTH - BUTTON_STARTGAME_WIDTH) / 2, (WINDOW_WIDTH - BUTTON_STARTGAME_HEIGHT - 110) / 2);
	buttons.push_back(startButton);
	//帮助按钮
	Button* helpButton = CreateButton(BUTTON_HELP, bmp_HelpButton, BUTTON_HELP_WIDTH, BUTTON_HELP_HEIGHT,
		(WINDOW_WIDTH - BUTTON_HELP_WIDTH) / 2, (WINDOW_WIDTH - BUTTON_HELP_HEIGHT + 110) / 2);
	buttons.push_back(helpButton);
	//返回按钮
	Button* backButton = CreateButton(BUTTON_BACK, bmp_BackButton, BUTTON_BACK_WIDTH, BUTTON_BACK_HEIGHT,
		WINDOW_WIDTH - BUTTON_BACK_WIDTH - 20, 0);
	buttons.push_back(backButton);
	//单人游戏按钮
	Button* soloButton = CreateButton(BUTTON_SOLO, bmp_SoloButton, BUTTON_SOLO_WIDTH, BUTTON_SOLO_HEIGHT, 
		(WINDOW_WIDTH - BUTTON_SOLO_WIDTH)/2, (WINDOW_WIDTH - BUTTON_SOLO_HEIGHT - BUTTON_DUO_HEIGHT - 50)/2);
	buttons.push_back(soloButton);
	//双人游戏按钮
	Button* duoButton = CreateButton(BUTTON_DUO, bmp_DuoButton, BUTTON_DUO_WIDTH, BUTTON_DUO_HEIGHT, 
		(WINDOW_WIDTH - BUTTON_DUO_WIDTH)/2, (WINDOW_WIDTH - BUTTON_DUO_HEIGHT + 50)/2);
	buttons.push_back(duoButton);
	//继续游戏按钮
	Button* continueButton = CreateButton(BUTTON_CONTINUE, bmp_ContinueButton, BUTTON_CONTINUE_WIDTH, BUTTON_CONTINUE_HEIGHT,
		(WINDOW_WIDTH - BUTTON_CONTINUE_WIDTH)/2, 240);
	buttons.push_back(continueButton);
	//重新开始按钮
	Button* restartButton = CreateButton(BUTTON_RESTART, bmp_RestartButton, BUTTON_RESTART_WIDTH, BUTTON_RESTART_HEIGHT, 
		(WINDOW_WIDTH - BUTTON_CONTINUE_WIDTH)/2, 370);
	buttons.push_back(restartButton);
	//返回首页按钮
	Button* homepageButton = CreateButton(BUTTON_HOMEPAGE, bmp_HomepageButton, BUTTON_HOMEPAGE_WIDTH, BUTTON_HOMEPAGE_HEIGHT, 
		(WINDOW_WIDTH - BUTTON_HOMEPAGE_WIDTH)/2, 500);
	buttons.push_back(homepageButton);
	//再玩一次按钮
	Button* playagainButton = CreateButton(BUTTON_PLAYAGAIN, bmp_PlayAgainButton, BUTTON_PLAYAGAIN_WIDTH, BUTTON_PLAYAGAIN_HEIGHT, 
		(WINDOW_WIDTH - BUTTON_PLAYAGAIN_WIDTH)/2, (WINDOW_WIDTH - BUTTON_PLAYAGAIN_HEIGHT)/2);
	buttons.push_back(playagainButton);
	//初始化背景
	bmp_Background = InitBackGround(hWnd, bmp_Grass);
	InitSeasonBlockBitmaps(hWnd);


	//初始化开始场景
	InitStage(hWnd, STAGE_STARTMENU);

	//初始化主计时器
	SetTimer(hWnd, TIMER_GAMETIMER, TIMER_GAMETIMER_ELAPSE, NULL);
}

// 键盘按下事件处理函数
void KeyDown(HWND hWnd, WPARAM wParam, LPARAM lParam)
{
	switch (wParam)
	{
	case VK_UP:
		keyUpDown = true;
		break;
	case VK_DOWN:
		keyDownDown = true;
		break;
	case VK_LEFT:
		keyLeftDown = true;
		if (currentStage->stageID == STAGE_CHOOSE1) UpdateArrow(hWnd);
		if (currentStage->stageID == STAGE_CHOOSE2 && P2done == false) UpdateArrow(hWnd);
		break;
	case VK_RIGHT:
		keyRightDown = true;
		if (currentStage->stageID == STAGE_CHOOSE1) UpdateArrow(hWnd);
		if (currentStage->stageID == STAGE_CHOOSE2 && P2done == false) UpdateArrow(hWnd);
		break;
	case 'A':
		keyADown = true;
		if (currentStage->stageID == STAGE_CHOOSE1) UpdateArrow(hWnd);
		if (currentStage->stageID == STAGE_CHOOSE2 && P1done == false) UpdateArrow(hWnd);
		break;
	case 'D':
		keyDDown = true;
		if (currentStage->stageID == STAGE_CHOOSE1) UpdateArrow(hWnd);
		if (currentStage->stageID == STAGE_CHOOSE2 && P1done == false) UpdateArrow(hWnd);
		break;
	case 'W':
		keyWDown = true;
		break;
	case 'S':
		keySDown = true;
		break;
	case VK_SPACE:
		if (currentStage->stageID == STAGE_CHOOSE1) {InitStage(hWnd, STAGE_1); break;}
		if (currentStage->stageID == STAGE_CHOOSE2 && P2done == true) {InitStage(hWnd, STAGE_2); break;}
		if (currentStage->stageID == STAGE_CHOOSE2 && P2done == false) P1done = true;
		PlaceBubbleByKey(hWnd, VK_SPACE);
		break;
	case VK_RETURN:
		if (currentStage->stageID == STAGE_CHOOSE2 && P1done == true) {InitStage(hWnd, STAGE_2); break;}
		if (currentStage->stageID == STAGE_CHOOSE2 && P1done == false) P2done = true;
		PlaceBubbleByKey(hWnd, VK_RETURN);
		break;
	case VK_ESCAPE:
		if (currentStage->stageID >= STAGE_1 && currentStage->stageID <= STAGE_2)
		{
			if (pauseMenuOpen)
				ClosePauseMenu(hWnd);
			else
				OpenPauseMenu(hWnd);
		}
		break;
	default:
		break;
	}
}

// 键盘松开事件处理函数
void KeyUp(HWND hWnd, WPARAM wParam, LPARAM lParam)
{
	switch (wParam)
	{
	case VK_UP:
		keyUpDown = false;
		break;
	case VK_DOWN:
		keyDownDown = false;
		break;
	case VK_LEFT:
		keyLeftDown = false;
		break;
	case VK_RIGHT:
		keyRightDown = false;
		break;
	case 'A':
		keyADown = false;
		break;
	case 'D':
		keyDDown = false;
		break;
	case 'W':
		keyWDown = false;
		break;
	case 'S':
		keySDown = false;
		break;
	default:
		break;
	}
}

// 鼠标左键按下事件处理函数
void LButtonDown(HWND hWnd, WPARAM wParam, LPARAM lParam)
{
	int x = LOWORD(lParam);
	int y = HIWORD(lParam);

	for (int i = 0; i < buttons.size(); i++)
	{
		Button* button = buttons[i];
		if (button->visible)
		{
			if (button->x <= x
				&& button->x + button->width >= x
				&& button->y <= y
				&& button->y + button->height >= y)
			{
				switch (button->buttonID) {
				case BUTTON_STARTGAME:
				{
					//TODO：判断进入哪个关卡
					InitStage(hWnd, STAGE_GAMEMODE); break;
				}
				case BUTTON_HELP:
				{
					InitStage(hWnd, STAGE_HELP); break;
				}
				case BUTTON_BACK:
				{
					InitStage(hWnd, STAGE_STARTMENU); break;
				}
				case BUTTON_SOLO:
				{
					InitStage(hWnd, STAGE_CHOOSE1); break;
				}
				case BUTTON_DUO:
				{
					InitStage(hWnd, STAGE_CHOOSE2); break;
				}
				case BUTTON_CONTINUE:
				{
					ClosePauseMenu(hWnd);
					break;
				}
				case BUTTON_RESTART:
				{
					// TODO: 处理按钮操作。
					int stageId = STAGE_1;

					if (currentStage != NULL && currentStage->stageID == STAGE_2)
					{
						stageId = STAGE_2;
					}

					InitStage(hWnd, stageId);
					break;
				}
				case BUTTON_HOMEPAGE:
				{
					// TODO: 处理按钮操作。
					CloseBattleBgm();
					InitStage(hWnd, STAGE_STARTMENU);
					break;
				}
				case BUTTON_PLAYAGAIN:
				{
					// TODO: 处理按钮操作。
					InitStage(hWnd, STAGE_STARTMENU);
					break;
				}
				default: break;
				}
				break;
			}
		}
	}

}

// 定时器事件处理函数
void DeleteUnits()
{
	for (int i = 0; i < (int)units.size(); i++) delete units[i];
	units.clear();
}

void DeleteBubbles()
{
	for (int i = 0; i < (int)bubbles.size(); i++) delete bubbles[i];
	bubbles.clear();
}

void DeleteExplosions()
{
	for (int i = 0; i < (int)explosions.size(); i++) delete explosions[i];
	explosions.clear();
}

void DeleteBrickBursts()
{
	for (int i = 0; i < (int)brickBursts.size(); i++) delete brickBursts[i];
	brickBursts.clear();
}

//只关掉仍登记在对象上的计时器，id 继续递增，避免重开后旧消息撞上新泡泡
void KillMatchTimers(HWND hWnd)
{
	for (int i = 0; i < (int)bubbles.size(); i++) KillTimer(hWnd, bubbles[i]->timer_id);
	for (int i = 0; i < (int)explosions.size(); i++) KillTimer(hWnd, explosions[i]->timer_id);
	for (int i = 0; i < (int)brickBursts.size(); i++) KillTimer(hWnd, brickBursts[i]->timer_id);
	for (int i = 0; i < (int)cdTimers.size(); i++) KillTimer(hWnd, cdTimers[i].timerId);
	for (int i = 0; i < (int)speedTimers.size(); i++) KillTimer(hWnd, speedTimers[i].timerId);
	KillTimer(hWnd, TIMER);
	cdTimers.clear();
	speedTimers.clear();
}

void ClearMatch(HWND hWnd)
{
	KillMatchTimers(hWnd);
	KillTimer(hWnd, TIMER_SETTLE);
	settlePending = false;
	DeleteUnits();
	DeleteBubbles();
	DeleteExplosions();
	DeleteBrickBursts();
	matchWinner = -1;
}

void ReleaseProjectiles(HWND hWnd)
{
	KillMatchTimers(hWnd);
	DeleteBubbles();
	DeleteExplosions();
	DeleteBrickBursts();
}

void ResetMapAndItems()
{
	static int lastMap = -1;

	int mapIndex;
	do
	{
		mapIndex = rand() % MAP_COUNT;
	} while (mapIndex == lastMap && MAP_COUNT > 1);

	lastMap = mapIndex;
	currentSeason = mapIndex;

	for (int i = 0; i < (int)(sizeof(map) / sizeof(map[0])); i++)
	{
		for (int j = 0; j < (int)(sizeof(map[0]) / sizeof(map[0][0])); j++)
		{
			map[i][j] = mapTemplates[mapIndex][i][j];
		}
	}

	for (int i = 0; i < (int)(sizeof(item) / sizeof(item[0])); i++)
	{
		for (int j = 0; j < (int)(sizeof(item[0]) / sizeof(item[0][0])); j++)
		{
			item[i][j] = ITEM_NONE;
		}
	}
}

void PlayBgm(const wchar_t* alias, const wchar_t* openCmd)
{
	// TODO: 播放指定的背景音乐。
	wchar_t cmd[160];

	wsprintf(cmd, L"close %s", alias);
	mciSendString(cmd, 0, 0, 0);

	mciSendString(openCmd, 0, 0, 0);

	wsprintf(cmd, L"play %s repeat", alias);
	mciSendString(cmd, 0, 0, 0);
}

void BindTimer(vector<TimerBind>& binds, HWND hWnd, Unit* unit, int& nextId, int elapse)
{
	TimerBind bind;
	bind.timerId = nextId++;
	bind.unit = unit;
	binds.push_back(bind);
	SetTimer(hWnd, bind.timerId, elapse, NULL);
}

Bubble* DetachBubble(int timerId)
{
	for (int i = 0; i < (int)bubbles.size(); i++)
	{
		if (bubbles[i]->timer_id == timerId)
		{
			Bubble* bubble = bubbles[i];
			bubbles.erase(bubbles.begin() + i);
			return bubble;
		}
	}
	return NULL;
}

Explosion* DetachExplosion(int timerId)
{
	for (int i = 0; i < (int)explosions.size(); i++)
	{
		if (explosions[i]->timer_id == timerId)
		{
			Explosion* explosion = explosions[i];
			explosions.erase(explosions.begin() + i);
			return explosion;
		}
	}
	return NULL;
}

BrickBurst* DetachBrickBurst(int timerId)
{
	for (int i = 0; i < (int)brickBursts.size(); i++)
	{
		if (brickBursts[i]->timer_id == timerId)
		{
			BrickBurst* burst = brickBursts[i];
			brickBursts.erase(brickBursts.begin() + i);
			return burst;
		}
	}
	return NULL;
}

Unit* TakeTimerUnit(vector<TimerBind>& binds, int timerId)
{
	for (int i = 0; i < (int)binds.size(); i++)
	{
		if (binds[i].timerId == timerId)
		{
			Unit* unit = binds[i].unit;
			binds.erase(binds.begin() + i);
			return unit;
		}
	}
	return NULL;
}

bool InMap(int row, int col)
{
	int rows = (int)(sizeof(map) / sizeof(map[0]));
	int cols = (int)(sizeof(map[0]) / sizeof(map[0][0]));
	return row >= 0 && col >= 0 && row < rows && col < cols;
}

void FinishMatch(HWND hWnd, int stageId)
{
	CloseBattleBgm();
	if (stageId == STAGE_WIN)
		PlayVictorySound();
	else if (stageId == STAGE_LOSE || stageId == STAGE_TIMEOUT)
		PlayDefeatSound();
	InitStage(hWnd, stageId);
}

void ScheduleSettle(HWND hWnd)
{
	if (settlePending) return;

	settlePending = true;
	SetTimer(hWnd, TIMER_SETTLE, 550, NULL);
}

void SettleMatch(HWND hWnd)
{
	// TODO: 根据单位存活状态判定对局结果。
	if (currentStage == NULL || units.size() < 2)return;

	if (currentStage->stageID == STAGE_1)
	{
		if (units[0]->alive == false)
		{
			matchWinner = -1;
			FinishMatch(hWnd, STAGE_LOSE);
		}
		else if (units[1]->alive == false)
		{
			matchWinner = 0;
			FinishMatch(hWnd, STAGE_WIN);
		}
	}
	else if (currentStage->stageID == STAGE_2)
	{
		bool p1Alive = units[0]->alive;
		bool p2Alive = units[1]->alive;

		if (!p1Alive && !p2Alive)
		{
			matchWinner = -1;
			FinishMatch(hWnd, STAGE_LOSE);
		}
		else if (!p1Alive)
		{
			matchWinner = 1;
			FinishMatch(hWnd, STAGE_WIN);
		}
		else if (!p2Alive)
		{
			matchWinner = 0;
			FinishMatch(hWnd, STAGE_WIN);
		}
	}
}

void TimerUpdate(HWND hWnd, WPARAM wParam, LPARAM lParam)
{
	int timerId = (int)wParam;
	if (timerId == TIMER)
	{
		TickCountdown(hWnd);
	}
	else if (Bubble* bubble = DetachBubble(timerId))
	{
		explode(hWnd, bubble);
		delete bubble;
		KillTimer(hWnd, timerId);
	}
	else if (Explosion* explosion = DetachExplosion(timerId))
	{
		delete explosion;
		KillTimer(hWnd, timerId);
	}
	else if (BrickBurst* burst = DetachBrickBurst(timerId))
	{
		delete burst;
		KillTimer(hWnd, timerId);
	}
	else if (Unit* unit = TakeTimerUnit(cdTimers, timerId))
	{
		FinishBubbleCooldown(unit);
		KillTimer(hWnd, timerId);
	}
	else if (Unit* unit = TakeTimerUnit(speedTimers, timerId))
	{
		EndSpeedPotion(unit);
		KillTimer(hWnd, timerId);
	}

	if (timerId == TIMER_GAMETIMER &&
		currentStage != NULL &&
		currentStage->stageID >= STAGE_1 &&
		currentStage->stageID <= STAGE_2 &&
		currentStage->timerOn == true
		)
		UpdateUnits(hWnd);

	//刷新显示
	InvalidateRect(hWnd, NULL, FALSE);
}



//TODO: 添加游戏需要的更多函数

// 添加按钮函数
Button* CreateButton(int buttonID, HBITMAP img, int width, int height, int x, int y)
{
	Button* button = new Button();
	button->buttonID = buttonID;
	button->img = img;
	button->width = width;
	button->height = height;
	button->x = x;
	button->y = y;

	button->visible = false;
	return button;
}

// 添加主角函数
Unit* CreateUnit(int side, int x, int y, int health, int max_bomb)
{
	Unit* unit = new Unit();
	unit->side = side;
	if (side == UNIT_SIDE_ME) {                //创建自己
		for (int i=0; i < MAX_ROLE_NUM; i++)   //选出被选中的角色
		{
			if (pointer[i] == 1)
			{
				unit->img = roles[i];
				break;
			}
		}
		unit->direction = UNIT_DIRECT_RIGHT;
		unit->vx = 6;
		unit->vy = 6;
	}
	else if (side == UNIT_SIDE_MATE) {              //创建队友
		for (int i=0; i < MAX_ROLE_NUM; i++)   //选出被选中的角色
		{
			if (pointer2[i] == 1)
			{
				unit->img = roles[i];
				break;
			}
		}
		unit->direction = UNIT_DIRECT_LEFT;
		unit->vx = 6;
		unit->vy = 6;
	}
	else if (side == UNIT_SIDE_RIVAL) {
		unit->img = bmp_Unit_Rival;

		for (int i = 0; i < MAX_ROLE_NUM; i++)
		{
			if (pointerAI[i] == 1)
			{
				unit->img = roles[i];
				break;
			}
		}

		unit->direction = UNIT_DIRECT_LEFT;
		unit->vx = 3;
		unit->vy = 3;
	}

	unit->state = UNIT_STATE_HOLD;


	unit->frame_row = unit->direction;
	unit->frame_column = 0;

	unit->frame_sequence = FRAMES_HOLD;
	unit->frame_count = FRAMES_HOLD_COUNT;
	unit->frame_id = 0;

	unit->x = x;
	unit->y = y;
	unit->alive = true;
	unit->isProbe = false;
	unit->dying = false;
	unit->deathTime = 0;
	unit->health = health;
	unit->bubblesleft = max_bomb;
	unit->max_bomb = max_bomb;
	unit->enhance_bomb = 0;
	unit->hasRevive = false;
	unit->hasShield = false;
	unit->invincibleUntil = 0;
	unit->frozenUntil = 0;
	return unit;
}



// 初始化游戏场景函数
void InitStage(HWND hWnd, int stageID)
{
	// 初始化场景实例
	if (currentStage != NULL) delete currentStage;
	currentStage = new Stage();
	currentStage->stageID = stageID;
	pauseMenuOpen = false;
	//创建开始界面
	if (stageID == STAGE_STARTMENU) {
		ClearMatch(hWnd);
		ResetMapAndItems();
		pointer[0] = 1; pointer[1] = 0; pointer[2] = 0; pointer[3] = 0; pointer[4] = 0;
		pointer2[0] = 0; pointer2[1] = 1; pointer2[2] = 0; pointer2[3] = 0; pointer2[4] = 0;
		pointerAI[0] = 0; pointerAI[1] = 1; pointerAI[2] = 0; pointerAI[3] = 0; pointerAI[4] = 0;
		P1done = false;
		P2done = false;
		currentStage->timerOn = false;
		//播放开始界面背景音乐
		PlayMenuBgm();
		//显示开始界面的按钮
		ShowTitleButtons();
	}
	//创建帮助界面
	if (stageID == STAGE_HELP)
	{
		currentStage->timerOn = false;
		ShowHelpButtons();
	}
	//创建选择游戏模式界面
	if (stageID == STAGE_GAMEMODE)
	{
		currentStage->timerOn = false;
		//显示选择游戏模式界面的按钮
		for (int i = 0; i < buttons.size(); i++)
		{
			Button* button = buttons[i];
			if (button->buttonID == BUTTON_SOLO || button->buttonID == BUTTON_DUO)
			{
				button->visible = true;
			}
			else
			{
				button->visible = false;
			}
		}
	}
	//创建单人选角色界面
	if (stageID == STAGE_CHOOSE1)
	{
		currentStage->timerOn = true;
		//显示单人选择角色模式界面的按钮
		pointer[0] = 1;
		pointer[1] = 0;
		pointer[2] = 0;
		pointer[3] = 0;
		pointer[4] = 0;

		pointerAI[0] = 0;
		pointerAI[1] = 1;
		pointerAI[2] = 0;
		pointerAI[3] = 0;
		pointerAI[4] = 0;

		P1done = false;
		P2done = false;

		for (int i = 0; i < buttons.size(); i++)
		{
			buttons[i]->visible = false;
		}
	}
	//创建双人选角色界面
	if (stageID == STAGE_CHOOSE2)
	{
		currentStage->timerOn = true;
		//显示双人选择角色模式界面的按钮
		pointer[0] = 1;
		pointer[1] = 0;
		pointer[2] = 0;
		pointer[3] = 0;
		pointer[4] = 0;

		pointer2[0] = 0;
		pointer2[1] = 1;
		pointer2[2] = 0;
		pointer2[3] = 0;
		pointer2[4] = 0;

		duoRoleNum = 5;
		P1done = false;
		P2done = false;

		for (int i = 0; i < buttons.size(); i++)
		{
			buttons[i]->visible = false;
		}
	}
	//创建游戏界面
	if (stageID >= STAGE_1 && stageID <= STAGE_2) //TODO：添加多个游戏场景
	{
		ClearMatch(hWnd);
		ResetMapAndItems();
		currentStage->timerOn = true;
		//切换bgm
		PlayBattleBgm();
		//显示游戏界面的按钮
		for (int i = 0; i < buttons.size(); i++)
		{
			Button* button = buttons[i];
			button->visible = false;
		}
		StartCountdown(hWnd);
		// 按场景初始化单位
		SpawnBattleUnits(stageID);
	}
	//创建游戏结算界面
	if (stageID == STAGE_LOSE || stageID == STAGE_WIN || stageID == STAGE_TIMEOUT)
	{
		ReleaseProjectiles(hWnd);
		CloseBattleBgm();
		currentStage->timerOn = false;
		//显示选择游戏模式界面的按钮
		ShowResultButtons();
	}

	//刷新显示
	InvalidateRect(hWnd, NULL, FALSE);
}

// TODO: 角色选择 —— 补绘双人选角界面的其余角色。
void DrawExtraDuoRoles(HDC hdc_memBuffer, HDC hdc_loadBmp)
{
	// TODO: 补绘双人选角页的其余角色。
	for (int i = 2;i < 4;++i)
	{
		SelectObject(hdc_loadBmp, roles[i]);

		TransparentBlt(
			hdc_memBuffer,
			50 + i * 225, 200,
			3 * UNIT_SIZE_X, 3 * UNIT_SIZE_Y,
			hdc_loadBmp,
			0, 0,
			UNIT_BITMAP_SIZE_X, UNIT_BITMAP_SIZE_Y,
			RGB(255, 255, 255)
		);

		duoRoleNum = 4;
	}
}

void KeepDuoPointerInRange(int* selected, int* other, int roleNum)
{
	for (int i = 0; i < roleNum && i < MAX_ROLE_NUM; i++)
		if (selected[i] == 1) return;
	for (int i = 0; i < MAX_ROLE_NUM; i++) selected[i] = 0;
	for (int i = 0; i < roleNum && i < MAX_ROLE_NUM; i++)
	{
		if (other[i] == 0)
		{
			selected[i] = 1;
			return;
		}
	}
}

//刷新箭头位置函数
void UpdateArrow(HWND hWnd)
{
	//单人选角色
	if (currentStage->stageID == STAGE_CHOOSE1)
	{
		// 玩家左右键：可在 4 个主角 + 小魔鬼中选择，跳过 AI 当前选中的角色
		if (keyRightDown)
		{
			for (int i = 0; i < MAX_ROLE_NUM; i++)
			{
				if (pointer[i] == 1)
				{
					for (int step = 1; step <= MAX_ROLE_NUM; step++)
					{
						int next = (i + step) % MAX_ROLE_NUM;
						if (pointerAI[next] == 0)
						{
							pointer[i] = 0;
							pointer[next] = 1;
							break;
						}
					}
					break;
				}
			}
		}

		if (keyLeftDown)
		{
			for (int i = 0; i < MAX_ROLE_NUM; i++)
			{
				if (pointer[i] == 1)
				{
					for (int step = 1; step <= MAX_ROLE_NUM; step++)
					{
						int next = ((i - step) % MAX_ROLE_NUM + MAX_ROLE_NUM) % MAX_ROLE_NUM;
						if (pointerAI[next] == 0)
						{
							pointer[i] = 0;
							pointer[next] = 1;
							break;
						}
					}
					break;
				}
			}
		}

		// A/D 选择 AI：可以选 4 个主角或小魔鬼，跳过玩家已选角色
		if (keyDDown)
		{
			for (int i = 0; i < MAX_ROLE_NUM; i++)
			{
				if (pointerAI[i] == 1)
				{
					for (int step = 1; step <= MAX_ROLE_NUM; step++)
					{
						int next = (i + step) % MAX_ROLE_NUM;
						if (pointer[next] == 0)
						{
							pointerAI[i] = 0;
							pointerAI[next] = 1;
							break;
						}
					}
					break;
				}
			}
		}

		if (keyADown)
		{
			for (int i = 0; i < MAX_ROLE_NUM; i++)
			{
				if (pointerAI[i] == 1)
				{
					for (int step = 1; step <= MAX_ROLE_NUM; step++)
					{
						int next = ((i - step) % MAX_ROLE_NUM + MAX_ROLE_NUM) % MAX_ROLE_NUM;
						if (pointer[next] == 0)
						{
							pointerAI[i] = 0;
							pointerAI[next] = 1;
							break;
						}
					}
					break;
				}
			}
		}
	}
	//双人选角色。光标范围是已经画出来的角色，对方已经站着的那个会跳过
	if (currentStage->stageID == STAGE_CHOOSE2)
	{
		int roleNum = duoRoleNum;
		KeepDuoPointerInRange(pointer, pointer2, roleNum);
		KeepDuoPointerInRange(pointer2, pointer, roleNum);
		//玩家1
		if (keyDDown)
		{
			for (int i=0; i<roleNum; i++)
			{
				if (pointer[i] == 1)                    //检查玩家2的角色是否为箭头指向的下一个角色
				{
					if (pointer2[(i+1)%roleNum] == 0)
					{
						pointer[i] = 0;
						pointer[(i+1)%roleNum] = 1;
						break;
					}
					else if (pointer2[(i+1)%roleNum] == 1)
					{
						pointer[i] = 0;
						pointer[(i+2)%roleNum] = 1;
						break;
					}
				}
			}
		}
		if (keyADown)
		{
			for (int i=0; i<roleNum; i++)
			{
				if (pointer[i] == 1)
				{
					if (pointer2[((i-1)%roleNum+roleNum)%roleNum] == 0)
					{
						pointer[i] = 0;
						pointer[((i-1)%roleNum+roleNum)%roleNum] = 1;
						break;
					}
					else if (pointer2[((i-1)%roleNum+roleNum)%roleNum] == 1)
					{
						pointer[i] = 0;
						pointer[((i-2)%roleNum+roleNum)%roleNum] = 1;
						break;
					}
				}
			}
		}
		//玩家2
		if (keyRightDown)
		{
			for (int i=0; i<roleNum; i++)
			{
				if (pointer2[i] == 1)                    //检查玩家1的角色是否为箭头指向的下一个角色
				{
					if (pointer[(i+1)%roleNum] == 0)
					{
						pointer2[i] = 0;
						pointer2[(i+1)%roleNum] = 1;
						break;
					}
					else if (pointer[(i+1)%roleNum] == 1)
					{
						pointer2[i] = 0;
						pointer2[(i+2)%roleNum] = 1;
						break;
					}
				}
			}
		}
		if (keyLeftDown)
		{
			for (int i=0; i<roleNum; i++)
			{
				if (pointer2[i] == 1)
				{
					if (pointer[((i-1)%roleNum+roleNum)%roleNum] == 0)
					{
						pointer2[i] = 0;
						pointer2[((i-1)%roleNum+roleNum)%roleNum] = 1;
						break;
					}
					else if (pointer[((i-1)%roleNum+roleNum)%roleNum] == 1)
					{
						pointer2[i] = 0;
						pointer2[((i-2)%roleNum+roleNum)%roleNum] = 1;
						break;
					}
				}
			}
		}
	}
}


// 刷新单位状态函数
void UpdateUnits(HWND hWnd)
{
	//先判断是否存活，再刷新行为
	BasicMove(hWnd);
	if (currentStage->stageID == STAGE_1 &&
		units.size() >= 2 &&
		units[1]->alive == true) {
		UnitBehaviour_Rival(hWnd);
	}
	UpdateBubbles(hWnd);


}

bool MoveUnitStep(HWND hWnd, Unit* unit)
{
    if (unit == NULL) return false;

    bool blocked = Collision_detection(hWnd, unit);

    // 水平移动被墙挡住时，尝试自动上下微调，沿墙面滑过去
    if (blocked &&
        (unit->direction == UNIT_DIRECT_LEFT ||
         unit->direction == UNIT_DIRECT_RIGHT))
    {
        int neededOffset = 0;
        int slideSign = 0;

        for (int offset = 2; offset <= 32; offset += 2)
        {
            Unit probe = *unit;
            probe.isProbe = true;

            probe.y = unit->y - offset;
            if (!Collision_detection(hWnd, &probe))
            {
                neededOffset = offset;
                slideSign = -1;
                break;
            }

            probe.y = unit->y + offset;
            if (!Collision_detection(hWnd, &probe))
            {
                neededOffset = offset;
                slideSign = 1;
                break;
            }
        }

        // 每帧只调整一小步，避免看起来像瞬移
        if (neededOffset > 0)
        {
            const int slideStep = 2;
            int step = (neededOffset < slideStep) ? neededOffset : slideStep;
            unit->y += slideSign * step;
        }
    }

    // Vertical movement can be blocked when the body is slightly offset next
    // to a side wall. Slide sideways toward the open cell center instead of
    // freezing in place.
    if (blocked &&
        (unit->direction == UNIT_DIRECT_UP || unit->direction == UNIT_DIRECT_DOWN))
    {
        int neededOffset = 0;
        int slideSign = 0;

        for (int offset = 2; offset <= 32; offset += 2)
        {
            Unit probe = *unit;
            probe.isProbe = true;

            probe.x = unit->x - offset;
            if (!Collision_detection(hWnd, &probe))
            {
                neededOffset = offset;
                slideSign = -1;
                break;
            }

            probe.x = unit->x + offset;
            if (!Collision_detection(hWnd, &probe))
            {
                neededOffset = offset;
                slideSign = 1;
                break;
            }
        }

        if (neededOffset > 0)
        {
            const int slideStep = 2;
            int step = (neededOffset < slideStep) ? neededOffset : slideStep;
            unit->x += slideSign * step;
        }
    }

    if (blocked)
        return false;

    switch (unit->direction)
    {
    case UNIT_DIRECT_LEFT:
        unit->x -= unit->vx;
        break;
    case UNIT_DIRECT_UP:
        unit->y -= unit->vy;
        break;
    case UNIT_DIRECT_RIGHT:
        unit->x += unit->vx;
        break;
    case UNIT_DIRECT_DOWN:
        unit->y += unit->vy;
        break;
    default:
        break;
    };

    return true;
}

void MoveUnit(HWND hWnd, Unit* unit, bool keyLeft, bool keyUp, bool keyRight, bool keyDown)
{
	if (unit == NULL) return;
	if (IsUnitFrozen(unit))
	{
		unit->state = UNIT_STATE_HOLD;
		unit->frame_sequence = FRAMES_HOLD;
		unit->frame_count = FRAMES_HOLD_COUNT;
		unit->frame_id = 0;
		unit->frame_column = 0;
		unit->frame_row = unit->direction;
		return;
	}
	if (keyLeft || keyUp || keyRight || keyDown) {
		unit->state = UNIT_STATE_WALK;
		unit->frame_sequence = FRAMES_WALK;
		unit->frame_count = FRAMES_WALK_COUNT;
		if (keyLeft) {
			unit->direction = UNIT_DIRECT_LEFT;
		}
		else if (keyUp) {
			unit->direction = UNIT_DIRECT_UP;
		}
		else if (keyRight) {
			unit->direction = UNIT_DIRECT_RIGHT;
		}
		else if (keyDown) {
			unit->direction = UNIT_DIRECT_DOWN;
		}
		unit->frame_row = unit->direction;
	}
	else {
		unit->state = UNIT_STATE_HOLD;
		unit->frame_sequence = FRAMES_HOLD;
		unit->frame_count = FRAMES_HOLD_COUNT;
	}
	if (unit->state == UNIT_STATE_WALK)
	{
		MoveUnitStep(hWnd, unit);
	}
	unit->frame_id++;
	unit->frame_id = unit->frame_id % unit->frame_count;
	unit->frame_column = unit->frame_sequence[unit->frame_id];
}


//AI行为
void UnitBehaviour_Rival(HWND hWnd) {
	if (currentStage == NULL || units.size() < 2)return;
	
	Unit* rival = units[1];

	if (rival == NULL || !rival->alive)return;

	if (IsUnitFrozen(rival))
	{
		rival->state = UNIT_STATE_HOLD;
		rival->frame_sequence = FRAMES_HOLD;
		rival->frame_count = FRAMES_HOLD_COUNT;
		rival->frame_id = 0;
		rival->frame_column = 0;
		rival->frame_row = rival->direction;
		return;
	}

	//距离足够近时尝试攻击主角
	//动画运行到下一帧
	ComputerMove(hWnd);
	BasicAttack(hWnd);

	rival->frame_id++;
	rival->frame_id = rival->frame_id % rival->frame_count;
	rival->frame_column = rival->frame_sequence[rival->frame_id];
}

bool UnitHitsRect(Unit* unit, double left, double top, double right, double bottom, double upPad, double downPad, double vertPad, bool countBodyOverlap)
{
	int x = unit->x;
	int y = unit->y;
	bool yOverlap = (y - upPad < top && y + downPad > top) || (y - upPad < bottom && y + downPad > bottom);
	if (countBodyOverlap) {
		yOverlap = yOverlap || (y >= top && y <= bottom);
	}
	// The sprite is slightly wider than one cell. For vertical movement,
	// use a narrower body box so the AI cannot sink one third of its body
	// into a side wall while its center is still outside that wall.
	const double bodyHalfW = 0.42 * UNIT_SIZE_X;
	bool xOverlap = (x + bodyHalfW > left && x - bodyHalfW < right);

	bool collision_from_left = x + bodyHalfW >= left && x - bodyHalfW <= left && yOverlap && unit->direction == UNIT_DIRECT_RIGHT;
	bool collision_from_right = (x - bodyHalfW) <= right && (x + bodyHalfW) >= right && yOverlap && unit->direction == UNIT_DIRECT_LEFT;
	bool collision_from_top = (y - vertPad) <= top && (y + vertPad) >= top && xOverlap && unit->direction == UNIT_DIRECT_DOWN;
	bool collision_from_bottom = (y + vertPad) >= bottom && (y - vertPad) <= bottom && xOverlap && unit->direction == UNIT_DIRECT_UP;
	return collision_from_left || collision_from_right || collision_from_top || collision_from_bottom;
}

bool IsInFrontOfUnit(Unit* unit, double left, double top, double right, double bottom)
{
	const double halfW = 0.5 * UNIT_SIZE_X;
	const double halfH = 0.5 * UNIT_SIZE_Y;

	bool overlapsNow =
		unit->x + halfW > left &&
		unit->x - halfW<right &&
		unit->y + halfH>top &&
		unit->y - halfH < bottom;

	if (overlapsNow)
	{
		return true;
	}
	
	switch (unit->direction) {
	case UNIT_DIRECT_LEFT:
		return right <= unit->x;
	case UNIT_DIRECT_RIGHT:
		return left >= unit->x;
	case UNIT_DIRECT_UP:
		return bottom <= unit->y;
	case UNIT_DIRECT_DOWN:
		return top >= unit->y;
	default:
		return false;
	}
}

//碰撞检测函数
// TODO: 碰撞检测 —— 人物会被棋盘边界、砖块和已放下的泡泡挡住
bool Collision_detection(HWND hWnd, Unit* unit)
{
	// TODO: 检测边界、地形、道具和炸弹。
	if (unit == NULL)return true;

	const int rows = (int)(sizeof(map) / sizeof(map[0]));
	const int cols = (int)(sizeof(map[0]) / sizeof(map[0][0]));
	const double boardWidth = cols * BG_CELL_WIDTH;
	const double boardHeight = rows * BG_CELL_HEIGHT;
	const double halfW = 0.5 * BATTLE_UNIT_SIZE_X;
	const double halfH = 0.5 * BATTLE_UNIT_SIZE_Y;
	const double collisionHalfW = 0.5 * BATTLE_UNIT_SIZE_X - 1.0;
	const double collisionHalfH = 0.5 * BATTLE_UNIT_SIZE_Y - 2.0;

	// 水平移动使用“中心到脚底”的下半身碰撞体：
	// 允许头顶向上穿模，但不允许下半身横向进入墙体。


	// 垂直方向：向下以脚底为界，向上允许头顶适度穿模。


	double nextX = unit->x;
	double nextY = unit->y;
	switch (unit->direction) {
	case UNIT_DIRECT_LEFT: nextX -= unit->vx; break;
	case UNIT_DIRECT_RIGHT: nextX += unit->vx; break;
	case UNIT_DIRECT_UP: nextY -= unit->vy; break;
	case UNIT_DIRECT_DOWN: nextY += unit->vy; break;
	default: break;
	}

	if (nextX - collisionHalfW < 0 || nextX + collisionHalfW > boardWidth ||
		nextY - collisionHalfH < 0 || nextY + collisionHalfH > boardHeight) {
		return true;
	}

	double bodyLeft = nextX - collisionHalfW;
	double bodyRight = nextX + collisionHalfW;
	double bodyTop = nextY - collisionHalfH;
	double bodyBottom = nextY + collisionHalfH;

	for (int r = 0;r < rows;++r) {
		for (int c = 0;c < cols;++c) {
			if (map[r][c] == 0) continue;

			double left = c * BG_CELL_WIDTH;
			double top = r * BG_CELL_HEIGHT;
			double right = left + BG_CELL_WIDTH;
			double bottom = top + BG_CELL_HEIGHT;

			if (bodyRight > left && bodyLeft < right &&
				bodyBottom > top && bodyTop < bottom) {
				return true;
			}
		}
	}

	int unitCol = unit->x / BG_CELL_WIDTH;
	int unitRow = unit->y / BG_CELL_HEIGHT;

	for (int i = 0; i < (int)bubbles.size();++i) {
		Bubble* bubble = bubbles[i];
		int bubbleCol = bubble->x / BG_CELL_WIDTH;
		int bubbleRow = bubble->y / BG_CELL_HEIGHT;

		// A unit must be able to walk off its own freshly placed bubble.
		if (bubble->owner == unit->side)
			continue;

		if (bubbleCol == unitCol && bubbleRow == unitRow)
			continue;

		double left = bubbleCol * BG_CELL_WIDTH;
		double top = bubbleRow * BG_CELL_HEIGHT;
		double right = left + BG_CELL_WIDTH;
		double bottom = top + BG_CELL_HEIGHT;

		if (bodyRight > left && bodyLeft < right &&
			bodyBottom > top && bodyTop < bottom) {
			return true;
		}
	}

	if (!unit->isProbe &&
		(unit->side == UNIT_SIDE_ME ||
		unit->side == UNIT_SIDE_RIVAL ||
		unit->side == UNIT_SIDE_MATE)) {
		for (int r = 0;r < rows;++r) {
			for (int c = 0;c < cols;++c) {
				if (item[r][c] == ITEM_NONE)continue;

				double left = c * BG_CELL_WIDTH;
				double top = r * BG_CELL_HEIGHT;
				double right = left + BG_CELL_WIDTH;
				double bottom = top + BG_CELL_HEIGHT;

				if (nextX + halfW > left && nextX - halfW < right &&
					nextY + halfH > top && nextY - halfH < bottom) {
					int picked = item[r][c];

					// 复活徽章、护盾最多持有 1 个；已有时不重复拾取，道具保留在地图上
					if (picked == ITEM_REVIVE && unit->hasRevive) continue;
					if (picked == ITEM_SHIELD && unit->hasShield) continue;

					item[r][c] = ITEM_NONE;
					PlayPickupSound();

					switch (picked) {
					case ITEM_SPEED: ApplySpeedPotion(hWnd, unit);break;
					case ITEM_HEART: ApplyHeart(unit);break;
					case ITEM_AMMO: ApplyAmmoBox(unit);break;
					case ITEM_POWER: ApplyPowerPotion(unit);break;
					case ITEM_REVIVE: ApplyRevivePotion(unit);break;
					case ITEM_FREEZE: ApplyFreezePotion(unit);break;
					case ITEM_SHIELD: ApplyShieldPotion(unit);break;
					default: break;
					}
				}
			}
		}
	}
	return false;
}

// 放置泡泡
void PlaceBubble(HWND hWnd, Unit* unit)
{
	// TODO: 检查放置条件并创建炸弹。
	if (currentStage == NULL || currentStage->timerOn == false)return;
	if (unit == NULL || unit->alive == false)return;
	if (IsUnitFrozen(unit))return;
	if (unit->bubblesleft <= 0)return;

	Bubble* newBubble = new Bubble();

	int bubbleCol = unit->x / BG_CELL_WIDTH;
	int bubbleRow = unit->y / BG_CELL_HEIGHT;

	if (!InMap(bubbleRow, bubbleCol) || map[bubbleRow][bubbleCol] != 0)
	{
		delete newBubble;
		return;
	}

	newBubble->x = bubbleCol * BG_CELL_WIDTH + BG_CELL_WIDTH / 2;
	newBubble->y = bubbleRow * BG_CELL_HEIGHT + BG_CELL_HEIGHT / 2;

	for (int i = 0;i < (int)bubbles.size();++i)
	{
		if (bubbles[i]->x == newBubble->x && bubbles[i]->y == newBubble->y)
		{
			delete newBubble;
			return;
		}
	}

	newBubble->count_down_duration = 2500;
	SetBubblePower(unit, newBubble);
	newBubble->frame_id = 0;
	newBubble->frame_colume = 0;
	newBubble->owner = unit->side;
	newBubble->img = (unit->side == UNIT_SIDE_ME) ? bmp_Bubble : bmp_BubbleP2;
	if (newBubble->img == NULL)
	{
		newBubble->img = bmp_Bubble;
	}
	newBubble->timer_id = next_bubble_timer_id++;

	bubbles.push_back(newBubble);
	SetTimer(hWnd, newBubble->timer_id, newBubble->count_down_duration, NULL);
	PlayPlaceSound();

	unit->bubblesleft--;
	StartBubbleCooldown(hWnd, unit);
}

//更新泡泡的帧动画
void UpdateBubbles(HWND hWnd)
{
	for (int i = 0; i < bubbles.size(); i++) {
		Bubble* bubble = bubbles[i];
		bubble->frame_id = (bubble->frame_id + 1) % FRAMES_BUBBLE_COUNT;
		bubble->frame_colume = FRAMES_BUBBLE[bubble->frame_id];
	}
}

//爆炸效果
// TODO: 炸弹爆炸 —— 十字爆炸，可炸砖变成空地，并可能掉落道具
void explode(HWND hWnd, Bubble* bubble)
{
	// TODO: 计算爆炸范围，处理阻挡、毁砖、掉落和命中。
	if (bubble == NULL)return;

	PlayExplosionSound();

	const int rows = (int)(sizeof(map) / sizeof(map[0]));
	const int cols = (int)(sizeof(map[0]) / sizeof(map[0][0]));

	int centerRow = bubble->y / BG_CELL_HEIGHT;
	int centerCol = bubble->x / BG_CELL_WIDTH;

	if (!InMap(centerRow, centerCol))return;

	bool flamed[12][12] = { false };
	flamed[centerRow][centerCol] = true;

	const int dr[4] = { -1,1,0,0 };
	const int dc[4] = { 0,0,-1,1 };

	for (int dir = 0;dir < 4;++dir)
	{
		for (int k = 1;k <= bubble->range;++k)
		{
			int r = centerRow + dr[dir] * k;
			int c = centerCol + dc[dir] * k;

			if (!InMap(r, c))break;

			if (map[r][c] == 2 || map[r][c] == 3)break;

			flamed[r][c] = true;

			if (map[r][c] == 1)
			{
				BrickBurst* burst = new BrickBurst();
				burst->x = c * BG_CELL_WIDTH + BG_CELL_WIDTH / 2;
				burst->y = r * BG_CELL_HEIGHT + BG_CELL_HEIGHT / 2;
				burst->startTime = GetTickCount();
				burst->timer_id = next_brick_timer_id++;
				brickBursts.push_back(burst);
				SetTimer(hWnd, burst->timer_id, 420, NULL);

				map[r][c] = 0;
				
				if (rand() % 2 == 0)
				{
					item[r][c] = rand() % ITEM_KIND_COUNT;
				}

				break;
			}
		}
	}

	for (int r = 0;r < rows;++r)
	{
		for (int c = 0;c < cols;++c)
		{
			if (!flamed[r][c])continue;

			Explosion* explosion = new Explosion();
			explosion->img = bmp_explosion;
			explosion->x = c * BG_CELL_WIDTH + BG_CELL_WIDTH / 2;
			explosion->y = r * BG_CELL_HEIGHT + BG_CELL_HEIGHT / 2;
			explosion->duration = 200;
			explosion->timer_id = next_explosion_timer_id++;

			explosions.push_back(explosion);
			SetTimer(hWnd, explosion->timer_id, explosion->duration, NULL);
		}
	}

	bool anyDeath = false;

	for (int i = 0;i < (int)units.size();++i)
	{
		Unit* unit = units[i];

		// A unit is hit when its center is inside any flamed cell. This is the
		// cell-based rule used by the map/explosion itself, so standing on a
		// bomb always takes damage regardless of pixel offset inside the cell.
		int unitRow = unit->y / BG_CELL_HEIGHT;
		int unitCol = unit->x / BG_CELL_WIDTH;

		bool wasAlive = unit->alive;
		ApplyBlastHit(unit, InMap(unitRow, unitCol) && flamed[unitRow][unitCol]);

		if (wasAlive && !unit->alive)
			anyDeath = true;
	}

	if (anyDeath)
	{
		// Keep the game frame (and the explosion sprite) on screen briefly,
		// then switch to WIN/LOSE. This is the death animation.
		ScheduleSettle(hWnd);
	}
	else
	{
		SettleMatch(hWnd);
	}
}


// 绘图函数

void DrawResultScreen(HDC hdc_memBuffer, HDC hdc_loadBmp)
{
	// TODO: 绘制胜利、失败和超时结算画面。
	if (currentStage == NULL)return;

	if (currentStage->stageID == STAGE_WIN)
	{
		bool duoWin =
			matchWinner >= 0 &&
			matchWinner < (int)units.size() &&
			units.size() >= 2 &&
			units[1]->side == UNIT_SIDE_MATE &&
			units[matchWinner]->img != NULL;

		int winY = duoWin ? 395 : 200;

		SelectObject(hdc_loadBmp, bmp_Win);
		TransparentBlt(
			hdc_memBuffer,
			(WINDOW_WIDTH - 2 * WIN_SIZE_X) / 2, winY,
			2 * WIN_SIZE_X, 2 * WIN_SIZE_Y,
			hdc_loadBmp,
			0, 0,
			WIN_SIZE_X, WIN_SIZE_Y,
			RGB(255, 255, 255)
			);

		if (duoWin)
		{
			Unit* winner = units[matchWinner];
			HBITMAP arrow = (matchWinner == 0) ? bmp_Arrow : bmp_Arrow2;

			// Bright badge behind the arrow so the blue arrow does not blend
			// into the water-coloured top of the result background.
			HBRUSH badgeBrush = CreateSolidBrush(RGB(255, 246, 205));
			HPEN badgePen = CreatePen(PS_SOLID, 3, RGB(228, 175, 75));
			HBRUSH oldBadgeBrush = (HBRUSH)SelectObject(hdc_memBuffer, badgeBrush);
			HPEN oldBadgePen = (HPEN)SelectObject(hdc_memBuffer, badgePen);
			Ellipse(hdc_memBuffer, 442, 50, 582, 190);
			SelectObject(hdc_memBuffer, oldBadgeBrush);
			SelectObject(hdc_memBuffer, oldBadgePen);
			DeleteObject(badgeBrush);
			DeleteObject(badgePen);

			SelectObject(hdc_loadBmp, arrow);
			TransparentBlt(
				hdc_memBuffer,
				WINDOW_WIDTH / 2 - (ARROW_SIZE_X * 3) / 4, 60,
				(ARROW_SIZE_X * 3) / 2, (ARROW_SIZE_Y * 3) / 2,
				hdc_loadBmp,
				0, 0,
				ARROW_SIZE_X, ARROW_SIZE_Y,
				RGB(255, 255, 255)
			);

			int charW = (int)(UNIT_SIZE_X * 2);
			int charH = (int)(UNIT_SIZE_Y * 2);

			SelectObject(hdc_loadBmp, winner->img);
			TransparentBlt(
				hdc_memBuffer,
				WINDOW_WIDTH / 2 - charW / 2, 202,
				charW, charH,
				hdc_loadBmp,
				0, 0,
				UNIT_BITMAP_SIZE_X, UNIT_BITMAP_SIZE_Y,
				RGB(255, 255, 255)
			);
		}
	}
	else if (currentStage->stageID == STAGE_LOSE)
	{
		SelectObject(hdc_loadBmp, bmp_Lose);
		TransparentBlt(
			hdc_memBuffer,
			(WINDOW_WIDTH - (int)(1.5 * LOSE_SIZE_X)) / 2, 200,
			(int)(1.5 * LOSE_SIZE_X), (int)(1.5 * LOSE_SIZE_Y),
			hdc_loadBmp,
			0, 0,
			LOSE_SIZE_X, LOSE_SIZE_Y,
			RGB(255, 255, 255)
		);
	}
	else if (currentStage->stageID == STAGE_TIMEOUT)
	{
		SelectObject(hdc_loadBmp, bmp_TimeOut);
		TransparentBlt(
			hdc_memBuffer,
			(WINDOW_WIDTH - (int)(1.5 * TIMEOUT_SIZE_X)) / 2, 200,
			(int)(1.5 * TIMEOUT_SIZE_X), (int)(1.5 * TIMEOUT_SIZE_Y),
			hdc_loadBmp,
			0, 0,
			TIMEOUT_SIZE_X, TIMEOUT_SIZE_Y,
			RGB(255, 255, 255)
		);
	}
}

void DrawGameHud(HDC hdc_memBuffer, HDC hdc_loadBmp)
{
	if (currentStage->stageID == STAGE_1)
	{
		// TODO: 游戏主界面 —— 右侧栏显示双方血量、剩余炸弹和倒计时；双人侧栏见下方 STAGE_2
		SelectObject(hdc_loadBmp, bmp_solo_side_col);
			TransparentBlt(
				hdc_memBuffer,
				WINDOW_WIDTH - SIDE_COL_WIDTH,0,  //界面上起始绘制点
				SIDE_COL_WIDTH, SIDE_COL_HEIGHT,  //界面上绘制宽度高度
				hdc_loadBmp,
			    0, 0,                             //位图上起始绘制点
				SIDE_COL_WIDTH, SIDE_COL_HEIGHT,  //位图上绘制宽度高度
				RGB(255, 255, 255));
		//绘制血量和剩余炸弹数量
		Unit *unit = units[0];
		for (int i=0; i<unit->health; i++)
		{
			SelectObject(hdc_loadBmp, bmp_heart);
			TransparentBlt(
				hdc_memBuffer,
				22 + 12 * BG_CELL_WIDTH + i * HEART_WIDTH,303,  //界面上起始绘制点
				HEART_WIDTH, HEART_HEIGHT,  //界面上绘制宽度高度
				hdc_loadBmp,
			    0, 0,                             //位图上起始绘制点
				HEART_WIDTH, HEART_HEIGHT,  //位图上绘制宽度高度
				RGB(255, 255, 255));
		}
		for (int i=0; i<unit->bubblesleft; i++)
		{
			SelectObject(hdc_loadBmp, bmp_bomb);
			TransparentBlt(
				hdc_memBuffer,
				22 + 12 * BG_CELL_WIDTH + i * BOMB_WIDTH,367,  //界面上起始绘制点
				HEART_WIDTH, HEART_HEIGHT,  //界面上绘制宽度高度
				hdc_loadBmp,
			    0, 0,                             //位图上起始绘制点
				BOMB_WIDTH, BOMB_HEIGHT,  //位图上绘制宽度高度
				RGB(255, 255, 255));
		}
		unit = units[1];
		for (int i=0; i<unit->health; i++)
		{
			SelectObject(hdc_loadBmp, bmp_heart);
			TransparentBlt(
				hdc_memBuffer,
				22 + 12 * BG_CELL_WIDTH + i * HEART_WIDTH,560,  //界面上起始绘制点
				HEART_WIDTH, HEART_HEIGHT,  //界面上绘制宽度高度
				hdc_loadBmp,
			    0, 0,                             //位图上起始绘制点
				HEART_WIDTH, HEART_HEIGHT,  //位图上绘制宽度高度
				RGB(255, 255, 255));
		}
		for (int i=0; i<unit->bubblesleft; i++)
		{
			SelectObject(hdc_loadBmp, bmp_bomb);
			TransparentBlt(
				hdc_memBuffer,
				22 + 12 * BG_CELL_WIDTH + i * BOMB_WIDTH,624,  //界面上起始绘制点
				HEART_WIDTH, HEART_HEIGHT,  //界面上绘制宽度高度
				hdc_loadBmp,
			    0, 0,                             //位图上起始绘制点
				BOMB_WIDTH, BOMB_HEIGHT,  //位图上绘制宽度高度
				RGB(255, 255, 255));
		}
		//绘制倒计时
		//十位数
		SelectObject(hdc_loadBmp, nums[count_down/10]);
			TransparentBlt(
				hdc_memBuffer,
				22 + 12 * BG_CELL_WIDTH, 120,  //界面上起始绘制点
				HEART_WIDTH, HEART_HEIGHT,  //界面上绘制宽度高度
				hdc_loadBmp,
			    0, 0,                             //位图上起始绘制点
				NUM_WIDTH, NUM_HEIGHT,  //位图上绘制宽度高度
				RGB(255, 255, 255));
		//个位数
			SelectObject(hdc_loadBmp, nums[count_down%10]);
			TransparentBlt(
				hdc_memBuffer,
				22 + 12 * BG_CELL_WIDTH + NUM_WIDTH, 120,  //界面上起始绘制点
				HEART_WIDTH, HEART_HEIGHT,  //界面上绘制宽度高度
				hdc_loadBmp,
			    0, 0,                             //位图上起始绘制点
				NUM_WIDTH, NUM_HEIGHT,  //位图上绘制宽度高度
				RGB(255, 255, 255));
	}
	//绘制双人模式侧栏
	if (currentStage->stageID == STAGE_2)
	{
		SelectObject(hdc_loadBmp, bmp_duo_side_col);
			TransparentBlt(
				hdc_memBuffer,
				WINDOW_WIDTH - SIDE_COL_WIDTH,0,  //界面上起始绘制点
				SIDE_COL_WIDTH, SIDE_COL_HEIGHT,                                            //界面上绘制宽度高度
				hdc_loadBmp,
			    0, 0,                                                                                 //位图上起始绘制点
				SIDE_COL_WIDTH, SIDE_COL_HEIGHT,                                     //位图上绘制宽度高度
				RGB(255, 255, 255));
		//绘制血量和剩余炸弹数量
		Unit *unit = units[0];
		for (int i=0; i<unit->health; i++)
		{
			SelectObject(hdc_loadBmp, bmp_heart);
			TransparentBlt(
				hdc_memBuffer,
				24 + 12 * BG_CELL_WIDTH + i * HEART_WIDTH,303,  //界面上起始绘制点
				HEART_WIDTH, HEART_HEIGHT,  //界面上绘制宽度高度
				hdc_loadBmp,
			    0, 0,                             //位图上起始绘制点
				HEART_WIDTH, HEART_HEIGHT,  //位图上绘制宽度高度
				RGB(255, 255, 255));
		}
		for (int i=0; i<unit->bubblesleft; i++)
		{
			SelectObject(hdc_loadBmp, bmp_bomb);
			TransparentBlt(
				hdc_memBuffer,
				24 + 12 * BG_CELL_WIDTH + i * HEART_WIDTH,367,  //界面上起始绘制点
				HEART_WIDTH, HEART_HEIGHT,  //界面上绘制宽度高度
				hdc_loadBmp,
			    0, 0,                             //位图上起始绘制点
				HEART_WIDTH, HEART_HEIGHT,  //位图上绘制宽度高度
				RGB(255, 255, 255));
		}
		unit = units[1];
		for (int i=0; i<unit->health; i++)
		{
			SelectObject(hdc_loadBmp, bmp_heart);
			TransparentBlt(
				hdc_memBuffer,
				24 + 12 * BG_CELL_WIDTH + i * HEART_WIDTH,560,  //界面上起始绘制点
				HEART_WIDTH, HEART_HEIGHT,  //界面上绘制宽度高度
				hdc_loadBmp,
			    0, 0,                             //位图上起始绘制点
				HEART_WIDTH, HEART_HEIGHT,  //位图上绘制宽度高度
				RGB(255, 255, 255));
		}
		for (int i=0; i<unit->bubblesleft; i++)
		{
			SelectObject(hdc_loadBmp, bmp_bomb);
			TransparentBlt(
				hdc_memBuffer,
				24 + 12 * BG_CELL_WIDTH + i * HEART_WIDTH,624,  //界面上起始绘制点
				HEART_WIDTH, HEART_HEIGHT,  //界面上绘制宽度高度
				hdc_loadBmp,
			    0, 0,                             //位图上起始绘制点
				HEART_WIDTH, HEART_HEIGHT,  //位图上绘制宽度高度
				RGB(255, 255, 255));
		}
		//十位数
		SelectObject(hdc_loadBmp, nums[count_down/10]);
			TransparentBlt(
				hdc_memBuffer,
				22 + 12 * BG_CELL_WIDTH, 120,  //界面上起始绘制点
				HEART_WIDTH, HEART_HEIGHT,  //界面上绘制宽度高度
				hdc_loadBmp,
			    0, 0,                             //位图上起始绘制点
				NUM_WIDTH, NUM_HEIGHT,  //位图上绘制宽度高度
				RGB(255, 255, 255));
		//个位数
			SelectObject(hdc_loadBmp, nums[count_down%10]);
			TransparentBlt(
				hdc_memBuffer,
				22 + 12 * BG_CELL_WIDTH + NUM_WIDTH, 120,  //界面上起始绘制点
				HEART_WIDTH, HEART_HEIGHT,  //界面上绘制宽度高度
				hdc_loadBmp,
			    0, 0,                             //位图上起始绘制点
				NUM_WIDTH, NUM_HEIGHT,  //位图上绘制宽度高度
				RGB(255, 255, 255));
	}

	// 侧栏底部状态图标：复活 / 护盾 / 冰冻（单人、双人共用位置）
	if (currentStage->stageID == STAGE_1 || currentStage->stageID == STAGE_2)
	{
		if (units.size() >= 1)
			DrawHudStatusBadges(hdc_memBuffer, hdc_loadBmp, units[0], WINDOW_WIDTH - SIDE_COL_WIDTH + 14, 724, 30);
		if (units.size() >= 2)
			DrawHudStatusBadges(hdc_memBuffer, hdc_loadBmp, units[1], WINDOW_WIDTH - SIDE_COL_WIDTH + 134, 724, 30);

		// 最后 30 秒进度检测提示条
		if (count_down > 0 && count_down <= FINAL_COUNTDOWN_THRESHOLD)
		{
			FillAlphaRect(hdc_memBuffer, 96, 6, 576, 40, RGB(25, 20, 45), 195);
			DrawCenteredText(hdc_memBuffer, L"最后 30 秒：全体加速 · 泡泡范围 +1",
				384, 12, 22, RGB(255, 225, 95));
		}
	}
}

void DrawHelpScreen(HDC hdc_memBuffer, HDC hdc_loadBmp)
{
	// TODO: 绘制游戏帮助页。
	if (currentStage == NULL)return;

	if (currentStage->stageID != STAGE_HELP)return;

	SelectObject(hdc_loadBmp, bmp_Help_bg);
	BitBlt(
		hdc_memBuffer,
		0, 0,
		WINDOW_WIDTH, WINDOW_HEIGHT,
		hdc_loadBmp,
		0, 0,
		SRCCOPY
	);

	// 在帮助页底部补充新增机制与道具说明
	FillAlphaRect(hdc_memBuffer, 0, 716, WINDOW_WIDTH, 52, RGB(252, 248, 238), 245);
	FillAlphaRect(hdc_memBuffer, 0, 716, WINDOW_WIDTH, 3, RGB(235, 120, 150), 255);
	DrawCenteredText(hdc_memBuffer,
		L"最后 30 秒：全体加速 + 泡泡范围 +1 ｜ 受击后扣血并短暂无敌闪烁",
		WINDOW_WIDTH / 2, 718, 22, RGB(20, 60, 110));
	DrawCenteredText(hdc_memBuffer,
		L"新道具：复活徽章免死 1 次 ｜ 冰冻药水冻结 2 秒 ｜ 护盾药水抵挡 1 次爆炸",
		WINDOW_WIDTH / 2, 741, 22, RGB(30, 30, 30));
}

void DrawTitleScreen(HDC hdc_memBuffer, HDC hdc_loadBmp)
{
	// TODO: 标题界面 —— 绘制开始背景和游戏标题
	if (currentStage->stageID == STAGE_STARTMENU || currentStage->stageID == STAGE_GAMEMODE) {
		//绘制背景图片
		if (bmp_Beginning != NULL) {
			SelectObject(hdc_loadBmp, bmp_Beginning);
			BitBlt(
				hdc_memBuffer,
				0, 0,
				WINDOW_WIDTH, WINDOW_HEIGHT,
				hdc_loadBmp,
				0, 0,
				SRCCOPY
			);
		}
		//绘制游戏标题
		const int TITLE_SRC = 260;
		const int TITLE_DST = 520;

		SelectObject(hdc_loadBmp, bmp_Tittle);
		TransparentBlt(
			hdc_memBuffer,
			(WINDOW_WIDTH - TITLE_DST) / 2, 20,
			TITLE_DST, TITLE_DST,
			hdc_loadBmp,
			0, 0,
			TITLE_SRC, TITLE_SRC,
			RGB(255, 255, 255)
		);
	}
}

void DrawGrassBackground(HDC hdc_memBuffer, HDC hdc_loadBmp)
{
	// TODO: 背景图片 —— 对局先铺草地；开始、选角、帮助、侧栏在各自界面里绘制
	SelectObject(hdc_loadBmp, bmp_Background);

	BitBlt(hdc_memBuffer, 0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, hdc_loadBmp, 0, 0, SRCCOPY);
}

void LoadGameBitmaps(HINSTANCE hInstance)
{
	// 加载背景、按钮、角色和道具等位图资源。
	bmp_Grass = LoadBitmap(hInstance, MAKEINTRESOURCE(IDB_GRASS));
	bmp_Beginning = LoadBitmap(hInstance, MAKEINTRESOURCE(IDB_BEGINNING));
	bmp_Tittle = LoadBitmap(hInstance, MAKEINTRESOURCE(IDB_TITTLE));
	bmp_Help_bg = LoadBitmap(hInstance, MAKEINTRESOURCE(IDB_HELP_BG));
	bmp_StartButton = LoadBitmap(hInstance, MAKEINTRESOURCE(IDB_START));
	bmp_HelpButton = LoadBitmap(hInstance, MAKEINTRESOURCE(IDB_HELP));
	bmp_BackButton = LoadBitmap(hInstance, MAKEINTRESOURCE(IDB_BACK));
	bmp_SoloButton = LoadBitmap(hInstance, MAKEINTRESOURCE(IDB_SOLO));
	bmp_DuoButton = LoadBitmap(hInstance, MAKEINTRESOURCE(IDB_DUO));
	bmp_ContinueButton = LoadBitmap(hInstance, MAKEINTRESOURCE(IDB_CONTINUE));
	bmp_RestartButton = LoadBitmap(hInstance, MAKEINTRESOURCE(IDB_RESTART));
	bmp_HomepageButton = LoadBitmap(hInstance, MAKEINTRESOURCE(IDB_HOMEPAGE));
	bmp_PlayAgainButton = LoadBitmap(hInstance, MAKEINTRESOURCE(IDB_PLAYAGAIN));
	bmp_Choose = LoadBitmap(hInstance, MAKEINTRESOURCE(IDB_CHOOSE));
	bmp_ChooseHelp1 = LoadBitmap(hInstance, MAKEINTRESOURCE(IDB_CHOOSEHELP1));
	bmp_ChooseHelp2 = LoadBitmap(hInstance, MAKEINTRESOURCE(IDB_CHOOSEHELP2));
	bmp_Win = LoadBitmap(hInstance, MAKEINTRESOURCE(IDB_WIN));
	bmp_Lose = LoadBitmap(hInstance, MAKEINTRESOURCE(IDB_LOSE));
	bmp_TimeOut = LoadBitmap(hInstance, MAKEINTRESOURCE(IDB_TIMEOUT));
	bmp_Unit_Rival = LoadBitmap(hInstance, MAKEINTRESOURCE(IDB_RIVAL));
	bmp_Unit_Role1 = LoadBitmap(hInstance, MAKEINTRESOURCE(IDB_ROLE1));
	bmp_Unit_Role2 = LoadBitmap(hInstance, MAKEINTRESOURCE(IDB_ROLE2));
	bmp_Unit_Role3 = LoadBitmap(hInstance, MAKEINTRESOURCE(IDB_ROLE3));
	bmp_Unit_Role4 = LoadBitmap(hInstance, MAKEINTRESOURCE(IDB_ROLE4));
	bmp_Arrow = LoadBitmap(hInstance, MAKEINTRESOURCE(IDB_ARROW));
	bmp_Arrow2 = LoadBitmap(hInstance, MAKEINTRESOURCE(IDB_ARROW2));
	bmp_Bubble = LoadBitmap(hInstance, MAKEINTRESOURCE(IDB_BUBBLE));
	bmp_BubbleP2 = LoadBitmap(hInstance, MAKEINTRESOURCE(IDB_BUBBLE_P2));
	bmp_block = LoadBitmap(hInstance, MAKEINTRESOURCE(IDB_BLOCK));
	bmp_explosion = LoadBitmap(hInstance, MAKEINTRESOURCE(IDB_EXPLOSION));
	bmp_solo_side_col = LoadBitmap(hInstance, MAKEINTRESOURCE(IDB_SOLO_SIDE_COL));
	bmp_duo_side_col = LoadBitmap(hInstance, MAKEINTRESOURCE(IDB_DUO_SIDE_COL));
	bmp_heart = LoadBitmap(hInstance, MAKEINTRESOURCE(IDB_HEART));
	bmp_bomb = LoadBitmap(hInstance, MAKEINTRESOURCE(IDB_BOMB));
	bmp_speedup = LoadBitmap(hInstance, MAKEINTRESOURCE(IDB_SPEEDUP));
	bmp_bomb_expansion = LoadBitmap(hInstance, MAKEINTRESOURCE(IDB_BOMB_EXPANSION));
	bmp_bomb_enhance = LoadBitmap(hInstance, MAKEINTRESOURCE(IDB_BOMB_ENHANCE));
	bmp_0 = LoadBitmap(hInstance, MAKEINTRESOURCE(IDB_0));
	bmp_1 = LoadBitmap(hInstance, MAKEINTRESOURCE(IDB_1));
	bmp_2 = LoadBitmap(hInstance, MAKEINTRESOURCE(IDB_2));
	bmp_3 = LoadBitmap(hInstance, MAKEINTRESOURCE(IDB_3));
	bmp_4 = LoadBitmap(hInstance, MAKEINTRESOURCE(IDB_4));
	bmp_5 = LoadBitmap(hInstance, MAKEINTRESOURCE(IDB_5));
	bmp_6 = LoadBitmap(hInstance, MAKEINTRESOURCE(IDB_6));
	bmp_7 = LoadBitmap(hInstance, MAKEINTRESOURCE(IDB_7));
	bmp_8 = LoadBitmap(hInstance, MAKEINTRESOURCE(IDB_8));
	bmp_9 = LoadBitmap(hInstance, MAKEINTRESOURCE(IDB_9));
}
// TODO: 标题界面 —— 开始画面显示开始按钮
 void ShowTitleButtons()
{
	for (int i = 0; i < (int)buttons.size(); i++)
	{
		Button* button = buttons[i];
		if (button->buttonID == BUTTON_STARTGAME ||
			button->buttonID == BUTTON_HELP)
			button->visible = true;
		else
			button->visible = false;
	}
}

// TODO: 帮助界面 —— 独立帮助页，只显示右上角返回标题的按钮
void ShowHelpButtons()
{
	// TODO: 设置帮助页按钮的显示状态。
	for (int i = 0;i < (int)buttons.size();++i) {
		Button* button = buttons[i];
		if (button->buttonID == BUTTON_BACK)
			button->visible = true;
		else
			button->visible = false;
	}
}

// TODO: 暂停界面 —— Esc 暂停对局，背景音乐停止，并显示继续、重开、回标题
void OpenPauseMenu(HWND hWnd)
{
	// TODO: 暂停对局并显示暂停菜单。
	if (currentStage == NULL)return;
	if (currentStage->stageID != STAGE_1 && currentStage->stageID != STAGE_2)
		return;

	currentStage->timerOn = false;
	pauseMenuOpen = true;

	StopBattleBgm();

	for (int i = 0;i < (int)buttons.size();++i)
	{
		Button* button = buttons[i];

		if (button->buttonID == BUTTON_CONTINUE ||
			button->buttonID == BUTTON_RESTART ||
			button->buttonID == BUTTON_HOMEPAGE)
		{
			button->visible = true;
		}
		else
		{
			button->visible = false;
		}
	}

	InvalidateRect(hWnd, NULL, FALSE);
}

// TODO: 结束画面 —— 结算界面显示“再玩一次”，点击后回到标题
void ClosePauseMenu(HWND hWnd)
{
	if (currentStage == NULL) return;

	ResumeBattleBgm();
	currentStage->timerOn = true;
	pauseMenuOpen = false;

	for (int i = 0; i < (int)buttons.size(); ++i)
	{
		buttons[i]->visible = false;
	}

	InvalidateRect(hWnd, NULL, FALSE);
}

void ShowResultButtons()
{
	// TODO: 设置结算页按钮的显示状态。
	for (int i = 0;i < (int)buttons.size();++i)
	{
		Button* button = buttons[i];

		if (button->buttonID == BUTTON_PLAYAGAIN)
		{
			button->visible = true;

			bool duoWin =
				currentStage != NULL &&
				currentStage->stageID == STAGE_WIN &&
				units.size() >= 2 &&
				units[1]->side == UNIT_SIDE_MATE;

			button->y = duoWin
				? 595
				: (WINDOW_WIDTH - BUTTON_PLAYAGAIN_HEIGHT) / 2;
		}
		else
		{
			button->visible = false;
		}
	}
}

// TODO: 死亡检测 —— 开局血量传入 1，被炸到即死
void SpawnBattleUnits(int stageID)
{
	switch (stageID) {
	case STAGE_1:
		units.push_back(CreateUnit(UNIT_SIDE_ME, 160, 160, MAX_HEALTH, 1));
		units.push_back(CreateUnit(UNIT_SIDE_RIVAL, 608, 608, MAX_HEALTH, 1));
		break;
	case STAGE_2:
		units.push_back(CreateUnit(UNIT_SIDE_ME, 160, 160, MAX_HEALTH, 1));
		units.push_back(CreateUnit(UNIT_SIDE_MATE, 608, 608, MAX_HEALTH, 1));
		break;
	default:
		break;
	}

}

// TODO: 基本移动 —— 四方向移动。单人用方向键；双人玩家1用 WASD，玩家2用方向键
void BasicMove(HWND hWnd)
{
	if (currentStage == NULL)return;
	
	if (currentStage->stageID == STAGE_1) {
		if (units.size() >= 1 && units[0]->alive == true) {
			MoveUnit(hWnd, units[0], keyLeftDown, keyUpDown, keyRightDown, keyDownDown);
		}
	}
	else if (currentStage->stageID == STAGE_2) {
		if (units.size() >= 1 && units[0]->alive == true) {
			MoveUnit(hWnd, units[0], keyADown, keyWDown, keyDDown, keySDown);
		}

		if (units.size() >= 2 && units[1]->alive == true) {
			MoveUnit(hWnd, units[1], keyLeftDown, keyUpDown, keyRightDown, keyDownDown);
		}
	}

}

// TODO: 基本移动 —— 单人按空格放泡泡；双人玩家1按空格，玩家2按回车
void PlaceBubbleByKey(HWND hWnd, WPARAM key)
{
	if (key == VK_SPACE && currentStage->stageID >= STAGE_1 && currentStage->stageID <= STAGE_2 && units[0]->alive == true)
		PlaceBubble(hWnd, units[0]);
	if (key == VK_RETURN && currentStage->stageID == STAGE_2 && units[1]->alive == true)
		PlaceBubble(hWnd, units[1]);
}


// TODO: 背景音乐 —— 标题界面循环播放 bgm1，并先关掉对局音乐
void PlayMenuBgm()
{
	// TODO: 播放菜单背景音乐。
	mciSendString(L"close bgm2", 0, 0, 0);
	PlayBgm(L"bgm1", L"open resources\\bgm1.mp3 alias bgm1");
}

// TODO: 背景音乐 —— 进入对局后循环播放 bgm2
void PlayBattleBgm()
{
	// TODO: 播放对局背景音乐。
	mciSendString(L"close bgm1", 0, 0, 0);
	PlayBgm(L"bgm2", L"open resources\\bgm2.mp3 alias bgm2");
}

// TODO: 背景音乐 —— 暂停时停止对局音乐，继续时再接着播
void StopBattleBgm()
{
	// TODO: 暂停对局背景音乐。
	mciSendString(L"stop bgm2", 0, 0, 0);
}

// TODO: 背景音乐 —— 继续游戏时接着播放对局音乐
void ResumeBattleBgm()
{
	// TODO: 继续播放对局背景音乐。
	mciSendString(L"resume bgm2", 0, 0, 0);
}

// TODO: 背景音乐 —— 离开对局或进入结算时关闭对局音乐
void CloseBattleBgm()
{
	// TODO: 关闭对局背景音乐。
	mciSendString(L"close bgm2", 0, 0, 0);
}

// TODO: 倒计时 —— 开局 90 秒，每秒减 1
void StartCountdown(HWND hWnd)
{
	count_down = 90;
	SetTimer(hWnd, TIMER, 1000, NULL);
}

// 倒计时 —— 每秒减 1，减到 0 进入超时；减到 30 时触发“决战加速”
void TickCountdown(HWND hWnd)
{
	if (count_down > 0)
	{
		count_down--;

		if (count_down == FINAL_COUNTDOWN_THRESHOLD)
		{
			for (int i = 0; i < (int)units.size(); ++i)
			{
				Unit* unit = units[i];
				if (unit != NULL && unit->alive)
				{
					unit->vx += 3;
					unit->vy += 3;
				}
			}
			PlayFinalCountdownSound();
		}

		if (count_down == 0)
		{
			FinishMatch(hWnd, STAGE_TIMEOUT);
		}
	}

}

// TODO: 泡泡冷却 —— 放下后若还没到上限，约 3 秒补回一颗
void StartBubbleCooldown(HWND hWnd, Unit* unit)
{
	// TODO: 登记炸弹数量的补充计时。
	if (unit == NULL)return;

	if (unit->bubblesleft < unit->max_bomb)
	{
		BindTimer(cdTimers, hWnd, unit, next_CD_timer_id, 3000);
	}
}

// TODO: 泡泡冷却 —— 冷却结束，补回一颗泡泡
void FinishBubbleCooldown(Unit* unit)
{
	if (unit == NULL)return;

	if (unit->bubblesleft < unit->max_bomb)
	{
		unit->bubblesleft++;
	}
}

bool IsRectInCrossBlast(double x, double y, double halfW, double halfH,
	int bombRow, int bombCol, int range)
{
	auto overlapsCell = [&](int r, int c) -> bool
	{
		if (!InMap(r, c))
			return false;

		double centerX = c * BG_CELL_WIDTH + BG_CELL_WIDTH / 2.0;
		double centerY = r * BG_CELL_HEIGHT + BG_CELL_HEIGHT / 2.0;

		// Match the 60x60 explosion sprite, which is drawn centered in the cell.
		return abs(x - centerX) <= halfW && abs(y - centerY) <= halfH;
	};

	if (overlapsCell(bombRow, bombCol))
		return true;

	const int dr[4] = { -1, 1, 0, 0 };
	const int dc[4] = { 0, 0, -1, 1 };

	for (int dir = 0; dir < 4; ++dir)
	{
		for (int k = 1; k <= range; ++k)
		{
			if (overlapsCell(bombRow + dr[dir] * k, bombCol + dc[dir] * k))
				return true;
		}
	}

	return false;
}

bool IsCellInBubbleDanger(int row, int col)
{
	for (int i = 0;i < (int)bubbles.size();++i)
	{
		Bubble* bubble = bubbles[i];
		int bubbleRow = bubble->y / BG_CELL_HEIGHT;
		int bubbleCol = bubble->x / BG_CELL_WIDTH;

		if (row == bubbleRow && abs(col - bubbleCol) <= bubble->range)
			return true;

		if (col == bubbleCol && abs(row - bubbleRow) <= bubble->range)
			return true;
	}

	return false;
}

bool IsUnitInBubbleDanger(Unit* unit)
{
	if (unit == NULL)return false;

	return IsCellInBubbleDanger(
		unit->y / BG_CELL_HEIGHT,
		unit->x / BG_CELL_WIDTH);
}

bool CanMoveDirection(HWND hWnd, Unit* unit, int direction)
{
	bool currentDanger = IsUnitInBubbleDanger(unit);
	
	Unit prode = *unit;
	prode.isProbe = true;
	prode.direction = direction;

	if (Collision_detection(hWnd, &prode))
		return false;

	double nx = unit->x;
	double ny = unit->y;

	switch (direction)
	{
	case UNIT_DIRECT_LEFT: nx -= unit->vx;break;
	case UNIT_DIRECT_RIGHT: nx += unit->vx;break;
	case UNIT_DIRECT_UP: ny -= unit->vy;break;
	case UNIT_DIRECT_DOWN: ny += unit->vy;break;
	default: break;
	}

	int nextRow = (int)(ny / BG_CELL_HEIGHT);
	int nextCol = (int)(nx / BG_CELL_WIDTH);

	if (!currentDanger && IsCellInBubbleDanger(nextRow, nextCol))
		return false;

	return true;
}

int FindPathFirstDirection(Unit* from, Unit* to)
{
	if (from == NULL || to == NULL)return -1;

	const int rows = (int)(sizeof(map) / sizeof(map[0]));
	const int cols = (int)(sizeof(map[0]) / sizeof(map[0][0]));

	int startRow = from->y / BG_CELL_HEIGHT;
	int startCol = from->x / BG_CELL_WIDTH;
	int targetRow = to->y / BG_CELL_HEIGHT;
	int targetCol = to->x / BG_CELL_WIDTH;

	if (!InMap(startRow, startCol) || !InMap(targetRow, targetCol))
		return -1;

	if (startRow == targetRow && startCol == targetCol)
		return -1;

	bool visited[12][12] = { false };
	int firstDir[12][12];

	for (int r = 0;r < rows;++r)
	{
		for (int c = 0;c < cols;++c)
		{
			firstDir[r][c] = -1;
		}
	}

	int queueRow[144];
	int queueCol[144];
	int head = 0;
	int tail = 0;

	visited[startRow][startCol] = true;
	queueRow[tail] = startRow;
	queueCol[tail] = startCol;
	++tail;

	const int dr[4] = { -1,1,0,0 };
	const int dc[4] = { 0,0,-1,1 };
	const int dir[4] = {
		UNIT_DIRECT_UP,
		UNIT_DIRECT_DOWN,
		UNIT_DIRECT_LEFT,
		UNIT_DIRECT_RIGHT
	};

	while (head < tail)
	{
		int row = queueRow[head];
		int col = queueCol[head];
		++head;

		for (int i = 0;i < 4;++i)
		{
			int nr = row + dr[i];
			int nc = col + dc[i];

			if (!InMap(nr, nc) || visited[nr][nc])
				continue;

			if (map[nr][nc] != 0)
				continue;

			bool hasBubble = false;
			for (int b = 0;b < (int)bubbles.size();++b)
			{
				int br = bubbles[b]->y / BG_CELL_HEIGHT;
				int bc = bubbles[b]->x / BG_CELL_WIDTH;

				if (nr == br && nc == bc)
				{
					hasBubble = true;
					break;
				}
			}

			if (hasBubble)
				continue;

			visited[nr][nc] = true;

			if (row == startRow && col == startCol)
				firstDir[nr][nc] = dir[i];
			else
				firstDir[nr][nc] = firstDir[row][col];

			if (nr == targetRow && nc == targetCol)
				return firstDir[nr][nc];

			queueRow[tail] = nr;
			queueCol[tail] = nc;
			++tail;
		}
	}

	return -1;
}

void BuildAiDistanceMap(Unit* target, int dist[12][12], bool allowBricks)
{
	const int rows = (int)(sizeof(map) / sizeof(map[0]));
	const int cols = (int)(sizeof(map[0]) / sizeof(map[0][0]));

	for (int r = 0; r < rows; ++r)
		for (int c = 0; c < cols; ++c)
			dist[r][c] = 9999;

	if (target == NULL) return;

	int targetRow = target->y / BG_CELL_HEIGHT;
	int targetCol = target->x / BG_CELL_WIDTH;

	if (!InMap(targetRow, targetCol))
		return;

	int queueRow[144];
	int queueCol[144];
	int head = 0;
	int tail = 0;

	dist[targetRow][targetCol] = 0;
	queueRow[tail] = targetRow;
	queueCol[tail] = targetCol;
	++tail;

	const int dr[4] = { -1, 1, 0, 0 };
	const int dc[4] = { 0, 0, -1, 1 };

	while (head < tail)
	{
		int row = queueRow[head];
		int col = queueCol[head];
		++head;

		for (int i = 0; i < 4; ++i)
		{
			int nr = row + dr[i];
			int nc = col + dc[i];

			if (!InMap(nr, nc) || dist[nr][nc] != 9999)
				continue;

			if (map[nr][nc] != 0 && !(allowBricks && map[nr][nc] == 1))
				continue;

			bool hasBubble = false;
			for (int b = 0; b < (int)bubbles.size(); ++b)
			{
				int br = bubbles[b]->y / BG_CELL_HEIGHT;
				int bc = bubbles[b]->x / BG_CELL_WIDTH;

				if (nr == br && nc == bc)
				{
					hasBubble = true;
					break;
				}
			}

			if (hasBubble)
				continue;

			dist[nr][nc] = dist[row][col] + 1;
			queueRow[tail] = nr;
			queueCol[tail] = nc;
			++tail;
		}
	}
}

int OppositeDirection(int direction)
{
	switch (direction)
	{
	case UNIT_DIRECT_LEFT:  return UNIT_DIRECT_RIGHT;
	case UNIT_DIRECT_RIGHT: return UNIT_DIRECT_LEFT;
	case UNIT_DIRECT_UP:    return UNIT_DIRECT_DOWN;
	case UNIT_DIRECT_DOWN:  return UNIT_DIRECT_UP;
	default:                return -1;
	}
}

int FindEscapeFirstDirection(Unit* unit)
{
    if (unit == NULL) return -1;

    const int rows = (int)(sizeof(map) / sizeof(map[0]));
    const int cols = (int)(sizeof(map[0]) / sizeof(map[0][0]));

    int startRow = unit->y / BG_CELL_HEIGHT;
    int startCol = unit->x / BG_CELL_WIDTH;

    if (!InMap(startRow, startCol)) return -1;

    bool visited[12][12] = { false };
    int firstDir[12][12];

    for (int r = 0; r < rows; ++r)
        for (int c = 0; c < cols; ++c)
            firstDir[r][c] = -1;

    int queueRow[144];
    int queueCol[144];
    int head = 0;
    int tail = 0;

    visited[startRow][startCol] = true;
    queueRow[tail] = startRow;
    queueCol[tail] = startCol;
    ++tail;

    const int dr[4] = { -1, 1, 0, 0 };
    const int dc[4] = { 0, 0, -1, 1 };
    const int dir[4] = {
        UNIT_DIRECT_UP,
        UNIT_DIRECT_DOWN,
        UNIT_DIRECT_LEFT,
        UNIT_DIRECT_RIGHT
    };

    while (head < tail)
    {
        int row = queueRow[head];
        int col = queueCol[head];
        ++head;

        for (int i = 0; i < 4; ++i)
        {
            int nr = row + dr[i];
            int nc = col + dc[i];

            if (!InMap(nr, nc) || visited[nr][nc])
                continue;

            if (map[nr][nc] != 0)
                continue;

            bool hasBubble = false;
            for (int b = 0; b < (int)bubbles.size(); ++b)
            {
                int br = bubbles[b]->y / BG_CELL_HEIGHT;
                int bc = bubbles[b]->x / BG_CELL_WIDTH;

                if (nr == br && nc == bc)
                {
                    hasBubble = true;
                    break;
                }
            }

            if (hasBubble)
                continue;

            visited[nr][nc] = true;

            if (row == startRow && col == startCol)
                firstDir[nr][nc] = dir[i];
            else
                firstDir[nr][nc] = firstDir[row][col];

            // 找到任意一个不在泡泡爆炸范围内的格子
            if (!IsCellInBubbleDanger(nr, nc))
                return firstDir[nr][nc];

            queueRow[tail] = nr;
            queueCol[tail] = nc;
            ++tail;
        }
    }

    return -1;
}

bool AiCenteredOnAxis(Unit* unit, int direction, int tolerance)
{
	if (unit == NULL || direction == -1) return false;

	int value = direction == UNIT_DIRECT_LEFT || direction == UNIT_DIRECT_RIGHT
		? unit->x
		: unit->y;

	int cellSize = direction == UNIT_DIRECT_LEFT || direction == UNIT_DIRECT_RIGHT
		? BG_CELL_WIDTH
		: BG_CELL_HEIGHT;

	int offset = value % cellSize;
	return abs(offset - cellSize / 2) <= tolerance;
}

void SetAiMoveTarget(Unit* unit, int direction, double& targetX, double& targetY)
{
	targetX = unit->x;
	targetY = unit->y;

	int col = unit->x / BG_CELL_WIDTH;
	int row = unit->y / BG_CELL_HEIGHT;

	switch (direction)
	{
	case UNIT_DIRECT_LEFT:
		targetX = (col - 1) * BG_CELL_WIDTH + BG_CELL_WIDTH / 2;
		break;
	case UNIT_DIRECT_RIGHT:
		targetX = (col + 1) * BG_CELL_WIDTH + BG_CELL_WIDTH / 2;
		break;
	case UNIT_DIRECT_UP:
		targetY = (row - 1) * BG_CELL_HEIGHT + BG_CELL_HEIGHT / 2;
		break;
	case UNIT_DIRECT_DOWN:
		targetY = (row + 1) * BG_CELL_HEIGHT + BG_CELL_HEIGHT / 2;
		break;
	default:
		break;
	}
}

// TODO: 电脑走位 —— 躲开泡泡的爆炸范围，并朝玩家走近
void ComputerMove(HWND hWnd)
{
	// TODO: 实现 AI 的移动策略。
	if (currentStage == NULL || units.size() < 2)return;

	Unit* rival = units[1];
	Unit* me = units[0];

	if (rival == NULL || me == NULL)return;
	if (!rival->alive || !me->alive)return;

	const int dirs[4] = {
		UNIT_DIRECT_UP,
		UNIT_DIRECT_DOWN,
		UNIT_DIRECT_LEFT,
		UNIT_DIRECT_RIGHT
	};

	static int committedDir = -1;
	static double targetX = 0;
	static double targetY = 0;
	static int lastX = -1;
	static int lastY = -1;
	static int stuckFrames = 0;
	static int escapeCommittedDir = -1;
	static int lastMoveDir = -1;

	if (rival->x == lastX && rival->y == lastY)
	{
		++stuckFrames;
	}
	else
	{
		stuckFrames = 0;
		lastX = rival->x;
		lastY = rival->y;
	}
	
	bool inDanger = IsUnitInBubbleDanger(rival);
	int chosen = -1;
	bool keepCommitted = false;

	if (!inDanger)
	{
		escapeCommittedDir = -1;
		aiForcedEscapeDir = -1;
	}

	if (!inDanger &&
		committedDir != -1 &&
		CanMoveDirection(hWnd, rival, committedDir))
	{
		switch (committedDir)
		{
		case UNIT_DIRECT_LEFT:
			keepCommitted = (rival->x > targetX);
			break;
		case UNIT_DIRECT_RIGHT:
			keepCommitted = (rival->x < targetX);
			break;
		case UNIT_DIRECT_UP:
			keepCommitted = (rival->y > targetY);
			break;
		case UNIT_DIRECT_DOWN:
			keepCommitted = (rival->y < targetY);
			break;
		default:
			break;
		}
	}
	
	if (inDanger)
	{
		committedDir = -1;

		if (aiForcedEscapeDir != -1 &&
			CanMoveDirection(hWnd, rival, aiForcedEscapeDir))
		{
			chosen = aiForcedEscapeDir;
			escapeCommittedDir = aiForcedEscapeDir;
			SetAiMoveTarget(rival, chosen, targetX, targetY);
		}
		else
		{
			aiForcedEscapeDir = -1;

			// Keep one escape direction until the next cell center. Changing
			// direction in the middle of a cell makes the AI walk on the grid line.
			if (escapeCommittedDir != -1 &&
				CanMoveDirection(hWnd, rival, escapeCommittedDir))
			{
				bool reachedCenter =
					abs((int)rival->x - (int)targetX) <= (int)rival->vx &&
					abs((int)rival->y - (int)targetY) <= (int)rival->vy;

				if (reachedCenter)
					escapeCommittedDir = -1;
				else
					chosen = escapeCommittedDir;
			}

			if (chosen == -1)
			{
				int escapeDir = FindEscapeFirstDirection(rival);

				if (escapeDir != -1 &&
					CanMoveDirection(hWnd, rival, escapeDir))
				{
					chosen = escapeDir;
					escapeCommittedDir = escapeDir;
					SetAiMoveTarget(rival, chosen, targetX, targetY);
				}
				else
				{
					escapeCommittedDir = -1;

					for (int i = 0;i < 4;++i)
					{
						if (CanMoveDirection(hWnd, rival, dirs[i]))
						{
							chosen = dirs[i];
							escapeCommittedDir = chosen;
							SetAiMoveTarget(rival, chosen, targetX, targetY);
							break;
						}
					}
				}
			}
		}
	}
	else if (keepCommitted)
	{
		chosen = committedDir;
	}
	else
	{
		committedDir = -1;
		
		{

			int pathDir = FindPathFirstDirection(rival, me);

			if (pathDir != -1 &&
				CanMoveDirection(hWnd, rival, pathDir))
			{
				// Follow the actual shortest path. Do not replace it with an
				// arbitrary non-backtracking direction: that made the AI leave
				// the path and bounce up/down in dead-end corridors.
				chosen = pathDir;
			}
			else
			{
				// No open path: use a distance map that treats breakable bricks
				// as passable, so the AI walks toward a brick on the shortest
				// route to the player instead of bouncing in a dead-end lane.
				int digDist[12][12];
				BuildAiDistanceMap(me, digDist, true);

				const int dr[4] = { -1, 1, 0, 0 };
				const int dc[4] = { 0, 0, -1, 1 };

				int unitRow = rival->y / BG_CELL_HEIGHT;
				int unitCol = rival->x / BG_CELL_WIDTH;

				int bestOpenDist = 1000000;
				int bestOpenDir = -1;
				int bestBrickDist = 1000000;
				int bestBrickDir = -1;

				for (int i = 0; i < 4; ++i)
				{
					int nr = unitRow + dr[i];
					int nc = unitCol + dc[i];

					if (!InMap(nr, nc))
						continue;

					if (digDist[nr][nc] >= 9999)
						continue;

					if (map[nr][nc] == 0)
					{
						if (!CanMoveDirection(hWnd, rival, dirs[i]))
							continue;

						if (digDist[nr][nc] < bestOpenDist)
						{
							bestOpenDist = digDist[nr][nc];
							bestOpenDir = dirs[i];
						}
					}
					else if (map[nr][nc] == 1)
					{
						if (digDist[nr][nc] < bestBrickDist)
						{
							bestBrickDist = digDist[nr][nc];
							bestBrickDir = dirs[i];
						}
					}
				}

				int activeAiBombs = 0;
				for (int b = 0; b < (int)bubbles.size(); ++b)
				{
					if (bubbles[b]->owner == rival->side)
						++activeAiBombs;
				}

				bool canPlaceBomb = (rival->bubblesleft > 0 &&
					activeAiBombs < rival->max_bomb);
				int range = GetUnitBubbleRange(rival);

				if (bestOpenDir != -1)
				{
					// Keep moving along the digging route. BasicAttack can
					// still bomb an adjacent brick; stopping here caused the
					// AI to freeze when a bomb could not be placed.
					chosen = bestOpenDir;
				}
				else if (bestBrickDir != -1 && canPlaceBomb && HasEscapeAfterBomb(rival, range))
				{
					// Fully enclosed by bricks: stop and let TryBreakOut bomb.
					chosen = -1;
				}
			}
		}

		if (chosen != -1)
		{
			committedDir = chosen;
			SetAiMoveTarget(rival, chosen, targetX, targetY);
		}
	}

	if (stuckFrames > 25)
	{
		for (int i = 0;i < 4;++i)
		{
			if (dirs[i] == chosen)
				continue;

			if (CanMoveDirection(hWnd, rival, dirs[i]))
			{
				chosen = dirs[i];
				committedDir = chosen;
				SetAiMoveTarget(rival, chosen, targetX, targetY);
				break;
			}
		}

		stuckFrames = 0;
	}

	// Never stop or turn while the body center is on a cell border. If the
	// AI is between two cells, first move back to the center of the current
	// cell, then allow the next path decision.
	bool aiCentered =
		AiCenteredOnAxis(rival, UNIT_DIRECT_LEFT, 1) &&
		AiCenteredOnAxis(rival, UNIT_DIRECT_UP, 1);

	bool changingDirectionOrStopping =
		(chosen == -1) ||
		(lastMoveDir != -1 && chosen != lastMoveDir);

	if (changingDirectionOrStopping && !aiCentered)
	{
		int centerX = (rival->x / BG_CELL_WIDTH) * BG_CELL_WIDTH + BG_CELL_WIDTH / 2;
		int centerY = (rival->y / BG_CELL_HEIGHT) * BG_CELL_HEIGHT + BG_CELL_HEIGHT / 2;

		int alignDir = -1;

		if (rival->x != centerX)
			alignDir = (rival->x < centerX) ? UNIT_DIRECT_RIGHT : UNIT_DIRECT_LEFT;
		else if (rival->y != centerY)
			alignDir = (rival->y < centerY) ? UNIT_DIRECT_DOWN : UNIT_DIRECT_UP;

		if (alignDir != -1 && CanMoveDirection(hWnd, rival, alignDir))
		{
			chosen = alignDir;
			targetX = centerX;
			targetY = centerY;

			if (inDanger)
				escapeCommittedDir = chosen;
			else
				committedDir = chosen;
		}
	}

	if (chosen == -1)
	{
		rival->state = UNIT_STATE_HOLD;
		rival->frame_sequence = FRAMES_HOLD;
		rival->frame_count = FRAMES_HOLD_COUNT;

		committedDir = -1;
		stuckFrames = 0;
		return;
	}

	rival->direction = chosen;
	rival->frame_row = chosen;
	rival->state = UNIT_STATE_WALK;
	rival->frame_sequence = FRAMES_WALK;
	rival->frame_count = FRAMES_WALK_COUNT;

	if (MoveUnitStep(hWnd, rival))
	{
		lastMoveDir = chosen;

		// 64 is not divisible by the AI speed 3, so the AI can overshoot a
		// cell center by 1~2 px and immediately reverse next frame. Snap to
		// the fixed target center to remove that visible twitch.
		if (chosen == UNIT_DIRECT_LEFT || chosen == UNIT_DIRECT_RIGHT)
		{
			if (abs((int)rival->x - (int)targetX) <= (int)rival->vx)
				rival->x = targetX;
		}
		else if (chosen == UNIT_DIRECT_UP || chosen == UNIT_DIRECT_DOWN)
		{
			if (abs((int)rival->y - (int)targetY) <= (int)rival->vy)
				rival->y = targetY;
		}
	}
	else
	{
		// Walking into a wall while still playing the walk animation also
		// looks like twitching; hold instead.
		rival->state = UNIT_STATE_HOLD;
		rival->frame_sequence = FRAMES_HOLD;
		rival->frame_count = FRAMES_HOLD_COUNT;
	}
}

// TODO: 基本攻击 —— 电脑在距离足够近时放置泡泡
bool IsCellInBombBlast(int row, int col, int bombRow, int bombCol, int range)
{
    if (row == bombRow && abs(col - bombCol) <= range)
        return true;

    if (col == bombCol && abs(row - bombRow) <= range)
        return true;

    return false;
}

int FindStraightEscapeDirection(Unit* unit, int range)
{
    if (unit == NULL) return -1;

    int startRow = unit->y / BG_CELL_HEIGHT;
    int startCol = unit->x / BG_CELL_WIDTH;

    if (!InMap(startRow, startCol)) return false;

    const int dr[4] = { -1, 1, 0, 0 };
    const int dc[4] = { 0, 0, -1, 1 };
    const int maxSteps = (range > 1) ? 4 : 3;

    // Require a straight-line escape corridor. A BFS escape can pick a cell
    // that is technically reachable but requires turns the AI cannot finish
    // before the bomb explodes.
    for (int dir = 0; dir < 4; ++dir)
    {
        for (int step = 1; step <= maxSteps; ++step)
        {
            int nr = startRow + dr[dir] * step;
            int nc = startCol + dc[dir] * step;

            if (!InMap(nr, nc))
                break;

            if (map[nr][nc] != 0)
                break;

            bool hasBubble = false;
            for (int b = 0; b < (int)bubbles.size(); ++b)
            {
                int br = bubbles[b]->y / BG_CELL_HEIGHT;
                int bc = bubbles[b]->x / BG_CELL_WIDTH;

                if (nr == br && nc == bc)
                {
                    hasBubble = true;
                    break;
                }
            }

            if (hasBubble)
                break;

            double cellX = nc * BG_CELL_WIDTH + BG_CELL_WIDTH / 2.0;
            double cellY = nr * BG_CELL_HEIGHT + BG_CELL_HEIGHT / 2.0;

            if (!IsRectInCrossBlast(cellX, cellY, BLAST_HIT_HALF_W, BLAST_HIT_HALF_H,
                startRow, startCol, range))
            {
                const int dirValue[4] = {
                    UNIT_DIRECT_UP,
                    UNIT_DIRECT_DOWN,
                    UNIT_DIRECT_LEFT,
                    UNIT_DIRECT_RIGHT
                };
                return dirValue[dir];
            }
        }
    }

    return -1;
}

bool HasEscapeAfterBomb(Unit* unit, int range)
{
    if (unit == NULL) return false;

    int startRow = unit->y / BG_CELL_HEIGHT;
    int startCol = unit->x / BG_CELL_WIDTH;

    if (!InMap(startRow, startCol)) return false;

    const int maxDepth = (range > 1) ? 4 : 3;
    bool visited[12][12] = { false };
    int depth[12][12] = { 0 };
    int queueRow[144];
    int queueCol[144];
    int head = 0;
    int tail = 0;

    visited[startRow][startCol] = true;
    queueRow[tail] = startRow;
    queueCol[tail] = startCol;
    ++tail;

    const int dr[4] = { -1, 1, 0, 0 };
    const int dc[4] = { 0, 0, -1, 1 };

    while (head < tail)
    {
        int row = queueRow[head];
        int col = queueCol[head];
        ++head;

        for (int i = 0; i < 4; ++i)
        {
            int nr = row + dr[i];
            int nc = col + dc[i];

            if (!InMap(nr, nc) || visited[nr][nc])
                continue;

            if (map[nr][nc] != 0)
                continue;

            bool hasBubble = false;
            for (int b = 0; b < (int)bubbles.size(); ++b)
            {
                int br = bubbles[b]->y / BG_CELL_HEIGHT;
                int bc = bubbles[b]->x / BG_CELL_WIDTH;

                if (nr == br && nc == bc)
                {
                    hasBubble = true;
                    break;
                }
            }

            if (hasBubble)
                continue;

            int nextDepth = depth[row][col] + 1;
            if (nextDepth > maxDepth)
                continue;

            visited[nr][nc] = true;
            depth[nr][nc] = nextDepth;

            if (!IsCellInBombBlast(nr, nc, startRow, startCol, range))
                return true;

            queueRow[tail] = nr;
            queueCol[tail] = nc;
            ++tail;
        }
    }

    return false;
}

int FindBreakableDirection(Unit* unit, Unit* target)
{
	if (unit == NULL || target == NULL) return -1;

	const int dr[4] = { -1, 1, 0, 0 };
	const int dc[4] = { 0, 0, -1, 1 };
	const int dir[4] = {
		UNIT_DIRECT_UP,
		UNIT_DIRECT_DOWN,
		UNIT_DIRECT_LEFT,
		UNIT_DIRECT_RIGHT
	};

	int unitRow = unit->y / BG_CELL_HEIGHT;
	int unitCol = unit->x / BG_CELL_WIDTH;

	int digDist[12][12];
	BuildAiDistanceMap(target, digDist, true);

	int bestDir = -1;
	int bestDist = 1000000;

	for (int i = 0; i < 4; ++i)
	{
		int nr = unitRow + dr[i];
		int nc = unitCol + dc[i];

		if (!InMap(nr, nc) || map[nr][nc] != 1)
			continue;

		if (digDist[nr][nc] >= 9999)
			continue;

		if (digDist[nr][nc] < bestDist)
		{
			bestDist = digDist[nr][nc];
			bestDir = dir[i];
		}
	}

	return bestDir;
}

bool AiTryPlaceBomb(HWND hWnd, Unit* unit)
{
	if (unit == NULL || unit->bubblesleft <= 0 || unit->max_bomb <= 0)
		return false;

	static DWORD lastAiBombTime = 0;
	DWORD now = GetTickCount();

	if (now - lastAiBombTime < 900)
		return false;

	int activeBombs = 0;
	for (int i = 0; i < (int)bubbles.size(); ++i)
	{
		if (bubbles[i]->owner == unit->side)
			++activeBombs;
	}

	if (activeBombs >= unit->max_bomb)
		return false;

	int escapeRange = GetUnitBubbleRange(unit);
	int escapeDir = FindStraightEscapeDirection(unit, escapeRange);

	int before = unit->bubblesleft;
	PlaceBubble(hWnd, unit);

	if (unit->bubblesleft < before)
	{
		lastAiBombTime = now;
		aiForcedEscapeDir = escapeDir;
		return true;
	}

	return false;
}

bool TryBreakOut(HWND hWnd, Unit* unit, Unit* target)
{
	if (unit == NULL || target == NULL) return false;
	if (unit->bubblesleft <= 0) return false;
	if (IsUnitInBubbleDanger(unit)) return false;

	// Still connected to the player through empty cells: no need to dig.
	if (FindPathFirstDirection(unit, target) != -1)
		return false;

	// Only breakable bricks can be opened.
	if (FindBreakableDirection(unit, target) == -1)
		return false;

	// Do not suicide: there must be a safe cell outside the blast.
	int range = GetUnitBubbleRange(unit);
	if (!HasEscapeAfterBomb(unit, range))
		return false;

	return AiTryPlaceBomb(hWnd, unit);
}

void BasicAttack(HWND hWnd)
{
	// TODO: 判断 AI 放置炸弹的时机。
	if (currentStage == NULL || units.size() < 2)return;

	Unit* me = units[0];
	Unit* rival = units[1];

	if (!me->alive || !rival->alive)return;

	if (IsUnitInBubbleDanger(rival))
		return;

	// If bricks separate the AI from the player, bomb a nearby brick to open a path.
	if (TryBreakOut(hWnd, rival, me))
		return;

	int dx = me->x - rival->x;
	int dy = me->y - rival->y;
	int dist = (int)sqrt((double)dx * dx + (double)dy * dy);

	if (dist <= 64)
	{
		// 狭小空间里如果放完泡泡没有逃生路线，就不要自杀式放泡泡
		int range = GetUnitBubbleRange(rival);

		if (HasEscapeAfterBomb(rival, range))
		{
			AiTryPlaceBomb(hWnd, rival);
		}
	}
}

// TODO: 加速药水 —— 拾取后移速提高，持续约 3 秒
void ApplySpeedPotion(HWND hWnd, Unit* unit)
{
	// TODO: 处理加速道具效果。
	if (unit == NULL)return;

	unit->vx += 3;
	unit->vy += 3;

	BindTimer(speedTimers, hWnd, unit, next_speedup_timer_id, 3000);
}

// TODO: 加速药水 —— 约 3 秒后把这次提高的移速减回
void EndSpeedPotion(Unit* unit)
{
	// TODO: 结束加速效果。
	if (unit == NULL)return;

	unit->vx -= 3;
	unit->vy -= 3;
}

// TODO: 死亡检测 —— 拾取爱心后加 1 点血，上限 3，因此要多挨几下
void ApplyHeart(Unit* unit)
{
	// TODO: 处理回血道具效果。
	if (unit == NULL)return;

	if (unit->health < MAX_HEALTH)
		unit->health++;
}

// TODO: 弹药匣 —— 拾取后可同时放置的泡泡数加 1，上限 3
void ApplyAmmoBox(Unit* unit)
{
	// TODO: 处理弹药匣效果。
	if (unit == NULL)return;

	if (unit->max_bomb < MAX_BOMB)
	{
		unit->max_bomb++;
		unit->bubblesleft++;
	}
}

// TODO: 威力药水 —— 拾取后获得加强次数，下一颗泡泡爆炸范围变为 2 格
void ApplyPowerPotion(Unit* unit)
{
	// TODO: 处理威力药水效果。
	if (unit == NULL)return;

	if (unit->bubblesleft < unit->max_bomb)
	{
		unit->enhance_bomb++;
		unit->bubblesleft++;
	}
	else
	{
		unit->enhance_bomb++;
	}
}

int GetUnitBubbleRange(Unit* unit)
{
	if (unit == NULL) return 1;
	if (unit->enhance_bomb > 0) return 2;
	if (count_down <= FINAL_COUNTDOWN_THRESHOLD) return 2;
	return 1;
}

// 威力药水 + 末段决战：有加强次数时消耗一次；否则倒计时 <= 30 秒时范围 +1
void SetBubblePower(Unit* unit, Bubble* newBubble)
{
	if (unit == NULL || newBubble == NULL)return;

	if (unit->enhance_bomb > 0)
	{
		newBubble->range = 2;
		unit->enhance_bomb--;
	}
	else if (count_down <= FINAL_COUNTDOWN_THRESHOLD)
	{
		newBubble->range = 2;
	}
	else
	{
		newBubble->range = 1;
	}
}

bool IsUnitInvincible(Unit* unit)
{
	if (unit == NULL) return false;
	return (LONG)(GetTickCount() - unit->invincibleUntil) < 0;
}

bool IsUnitFrozen(Unit* unit)
{
	if (unit == NULL || !unit->alive) return false;
	return (LONG)(GetTickCount() - unit->frozenUntil) < 0;
}

// 受击顺序：无敌帧 > 护盾 > 扣血（仍存活则进入无敌帧）> 复活徽章 > 死亡
void ApplyBlastHit(Unit* unit, bool inFlame)
{
	if (unit == NULL || unit->alive == false)return;
	if (!inFlame) return;

	DWORD now = GetTickCount();
	if ((LONG)(now - unit->invincibleUntil) < 0) return;

	if (unit->hasShield)
	{
		unit->hasShield = false;
		unit->invincibleUntil = now + SHIELD_INVINCIBLE_MS;
		PlayShieldBreakSound();
		return;
	}

	unit->health--;

	if (unit->health > 0)
	{
		unit->invincibleUntil = now + INVINCIBLE_DURATION_MS;
		PlayHurtSound();
		return;
	}

	if (unit->hasRevive)
	{
		unit->hasRevive = false;
		unit->health = 1;
		unit->invincibleUntil = now + REVIVE_INVINCIBLE_MS;
		PlayReviveSound();
		return;
	}

	unit->health = 0;
	unit->alive = false;

	if (!unit->dying)
	{
		unit->dying = true;
		unit->deathTime = now;
		PlayDeathSound();
	}
}

void ApplyRevivePotion(Unit* unit)
{
	if (unit == NULL || unit->hasRevive) return;
	unit->hasRevive = true;
	PlayReviveSound();
}

void ApplyShieldPotion(Unit* unit)
{
	if (unit == NULL || unit->hasShield) return;
	unit->hasShield = true;
	PlayShieldSound();
}

void ApplyFreezePotion(Unit* user)
{
	if (user == NULL) return;

	DWORD until = GetTickCount() + FREEZE_DURATION_MS;
	bool frozeAny = false;
	for (int i = 0; i < (int)units.size(); ++i)
	{
		Unit* target = units[i];
		if (target == NULL || !target->alive) continue;
		if (target->side == user->side) continue;

		target->frozenUntil = until;
		frozeAny = true;
	}
	if (frozeAny)
	{
		PlayFreezeSound();
	}
}

void DrawSelectionLabel(HDC hdc, int centerX, int y, const wchar_t* text, COLORREF color)
{
    HFONT font = CreateFontW(
        24, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        ANTIALIASED_QUALITY, DEFAULT_PITCH, L"Microsoft YaHei");

    HFONT oldFont = (HFONT)SelectObject(hdc, font);
    SetBkMode(hdc, TRANSPARENT);

    int len = lstrlenW(text);
    SIZE size;
    GetTextExtentPoint32W(hdc, text, len, &size);
    int x = centerX - size.cx / 2;

    // 黑色阴影 + 彩色文字
    SetTextColor(hdc, RGB(0, 0, 0));
    TextOutW(hdc, x + 2, y + 2, text, len);

    SetTextColor(hdc, color);
    TextOutW(hdc, x, y, text, len);

    SelectObject(hdc, oldFont);
    DeleteObject(font);
}

void FillAlphaRect(HDC hdc, int x, int y, int w, int h, COLORREF color, BYTE alpha)
{
	HDC src = CreateCompatibleDC(hdc);
	HBITMAP bmp = CreateCompatibleBitmap(hdc, 64, 64);
	HBITMAP oldBmp = (HBITMAP)SelectObject(src, bmp);

	RECT rc = { 0, 0, 64, 64 };
	HBRUSH brush = CreateSolidBrush(color);
	FillRect(src, &rc, brush);
	DeleteObject(brush);

	BLENDFUNCTION blend;
	blend.BlendOp = AC_SRC_OVER;
	blend.BlendFlags = 0;
	blend.SourceConstantAlpha = alpha;
	blend.AlphaFormat = 0;
	AlphaBlend(hdc, x, y, w, h, src, 0, 0, 64, 64, blend);

	SelectObject(src, oldBmp);
	DeleteObject(bmp);
	DeleteDC(src);
}

void DrawCenteredText(HDC hdc, const wchar_t* text, int centerX, int y, int size, COLORREF color)
{
	HFONT font = CreateFontW(
		size, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
		DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
		ANTIALIASED_QUALITY, DEFAULT_PITCH, L"Microsoft YaHei");

	HFONT oldFont = (HFONT)SelectObject(hdc, font);
	SetBkMode(hdc, TRANSPARENT);

	int len = lstrlenW(text);
	SIZE sz;
	GetTextExtentPoint32W(hdc, text, len, &sz);
	int x = centerX - sz.cx / 2;

	SetTextColor(hdc, RGB(0, 0, 0));
	TextOutW(hdc, x + 3, y + 3, text, len);

	SetTextColor(hdc, color);
	TextOutW(hdc, x, y, text, len);

	SelectObject(hdc, oldFont);
	DeleteObject(font);
}

// 角色身上的状态表现：护盾光环、冰冻覆盖、复活徽章小标记
void DrawUnitStatusEffects(HDC hdc, Unit* unit)
{
	if (hdc == NULL || unit == NULL || !unit->alive) return;

	int cx = unit->x;
	int cy = unit->y;

	if (unit->hasShield)
	{
		HPEN outerPen = CreatePen(PS_SOLID, 3, RGB(70, 200, 255));
		HPEN innerPen = CreatePen(PS_SOLID, 1, RGB(200, 245, 255));
		HPEN oldPen = (HPEN)SelectObject(hdc, outerPen);
		HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));

		Ellipse(hdc, cx - 29, cy - 38, cx + 29, cy + 34);
		SelectObject(hdc, innerPen);
		Ellipse(hdc, cx - 25, cy - 34, cx + 25, cy + 30);

		SelectObject(hdc, oldPen);
		SelectObject(hdc, oldBrush);
		DeleteObject(outerPen);
		DeleteObject(innerPen);
	}

	if (IsUnitFrozen(unit))
	{
		FillAlphaRect(hdc, cx - 25, cy - 34, 50, 66, RGB(110, 205, 255), 110);

		HPEN pen = CreatePen(PS_SOLID, 2, RGB(220, 248, 255));
		HPEN oldPen = (HPEN)SelectObject(hdc, pen);
		HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
		Rectangle(hdc, cx - 25, cy - 34, cx + 25, cy + 32);

		MoveToEx(hdc, cx - 19, cy - 23, NULL);
		LineTo(hdc, cx - 9, cy - 12);
		MoveToEx(hdc, cx + 19, cy + 14, NULL);
		LineTo(hdc, cx + 9, cy + 3);
		MoveToEx(hdc, cx + 18, cy - 25, NULL);
		LineTo(hdc, cx + 10, cy - 15);
		MoveToEx(hdc, cx - 18, cy + 20, NULL);
		LineTo(hdc, cx - 11, cy + 10);

		SelectObject(hdc, oldPen);
		SelectObject(hdc, oldBrush);
		DeleteObject(pen);
	}

	if (unit->hasRevive)
	{
		int bx = cx + 20;
		int by = cy - 35;

		HBRUSH gold = CreateSolidBrush(RGB(255, 208, 70));
		HPEN outline = CreatePen(PS_SOLID, 2, RGB(150, 95, 10));
		HPEN crossPen = CreatePen(PS_SOLID, 3, RGB(35, 160, 88));

		HPEN oldPen = (HPEN)SelectObject(hdc, outline);
		HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, gold);
		Ellipse(hdc, bx - 9, by - 9, bx + 9, by + 9);

		SelectObject(hdc, crossPen);
		MoveToEx(hdc, bx - 4, by, NULL);
		LineTo(hdc, bx + 5, by);
		MoveToEx(hdc, bx, by - 5, NULL);
		LineTo(hdc, bx, by + 4);

		SelectObject(hdc, oldBrush);
		SelectObject(hdc, oldPen);
		DeleteObject(gold);
		DeleteObject(outline);
		DeleteObject(crossPen);
	}
}

// 侧栏底部状态图标：复活 / 护盾 / 冰冻
void DrawHudStatusBadges(HDC hdc, HDC hdcBmp, Unit* unit, int x, int y, int size)
{
	if (hdc == NULL || hdcBmp == NULL || unit == NULL || !unit->alive) return;

	int badgeIds[3];
	int count = 0;
	if (unit->hasRevive) badgeIds[count++] = ITEM_REVIVE;
	if (unit->hasShield) badgeIds[count++] = ITEM_SHIELD;
	if (IsUnitFrozen(unit)) badgeIds[count++] = ITEM_FREEZE;

	int step = size + 3;
	for (int i = 0; i < count; ++i)
	{
		int id = badgeIds[i];
		if (id < 0 || id >= (int)items.size() || items[id] == NULL) continue;

		SelectObject(hdcBmp, items[id]);
		TransparentBlt(
			hdc, x + i * step, y, size, size,
			hdcBmp, 0, 0, ITEM_WIDTH, ITEM_HEIGHT,
			RGB(255, 255, 255));
	}
}

void DrawPauseMenu(HDC hdc, HDC)
{
	if (!pauseMenuOpen) return;

	FillAlphaRect(hdc, 0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, RGB(0, 0, 0), 130);

	const int panelX = 252;
	const int panelY = 70;
	const int panelW = 520;
	const int panelH = 590;

	FillAlphaRect(hdc, panelX, panelY, panelW, panelH, RGB(35, 20, 10), 230);

	HPEN pen = CreatePen(PS_SOLID, 3, RGB(255, 210, 110));
	HPEN oldPen = (HPEN)SelectObject(hdc, pen);
	HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
	RoundRect(hdc, panelX, panelY, panelX + panelW, panelY + panelH, 28, 28);
	SelectObject(hdc, oldPen);
	SelectObject(hdc, oldBrush);
	DeleteObject(pen);

	DrawCenteredText(hdc, L"游戏暂停", WINDOW_WIDTH / 2, 105, 46, RGB(255, 226, 140));
	DrawCenteredText(hdc, L"PAUSED", WINDOW_WIDTH / 2, 162, 20, RGB(205, 170, 110));

	DrawCenteredText(hdc, L"按 Esc 或点击“继续游戏”返回对局",
		WINDOW_WIDTH / 2, 600, 22, RGB(238, 222, 190));
}

int GetBlockTileIndex(int row, int col)
{
	int value = map[row][col];

	if (value == 0)
	{
		// Pick one of four floor variants so the texture does not repeat obviously.
		return (row * 13 + col * 7 + row * col) % FLOOR_VARIANT_COUNT;
	}
	if (value == 1) return 4;
	if (value == 2) return 5;
	return 6;
}

void Paint(HWND hWnd)
{

	PAINTSTRUCT ps;
	HDC hdc_window = BeginPaint(hWnd, &ps);

	HDC hdc_memBuffer = CreateCompatibleDC(hdc_window);
	HDC hdc_loadBmp = CreateCompatibleDC(hdc_window);

	//初始化缓存
	HBITMAP	blankBmp = CreateCompatibleBitmap(hdc_window, WINDOW_WIDTH, WINDOW_HEIGHT);
	HBITMAP oldMemBmp = (HBITMAP)SelectObject(hdc_memBuffer, blankBmp);

	// 绘制背景到缓存
	DrawGrassBackground(hdc_memBuffer, hdc_loadBmp);

	// 按场景分类绘制内容到缓存
	DrawTitleScreen(hdc_memBuffer, hdc_loadBmp);
	//帮助界面
	DrawHelpScreen(hdc_memBuffer, hdc_loadBmp);
	//单人选角色界面
	if (currentStage->stageID == STAGE_CHOOSE1)
	{
		//绘制选角色背景图片
		SelectObject(hdc_loadBmp, bmp_Choose);
		for (int i=0; i < BG_ROWS; i++)
		{
			for (int j=0; j < BG_COLUMNS; j++)
			{
				TransparentBlt(
				hdc_memBuffer, j * BG_CELL_WIDTH, i * BG_CELL_HEIGHT,
				BG_CELL_WIDTH, BG_CELL_HEIGHT,
				hdc_loadBmp, 0,0,
				CHOOSE_BITMAP_WIDTH, CHOOSE_BITMAP_HEIGHT,
				RGB(255, 255, 255));
			}
		}
		//绘制单人选角帮助
		SelectObject(hdc_loadBmp, bmp_ChooseHelp1);
		TransparentBlt(
			hdc_memBuffer,
			300,500,                    //界面上起始绘制点
			CHOOSEHELP1_SIZE_X, CHOOSEHELP1_SIZE_Y,    //界面上绘制宽度高度
			hdc_loadBmp,
			0,0,                    //位图上绘制起点
			CHOOSEHELP1_SIZE_X, CHOOSEHELP1_SIZE_Y,   //位图上绘制宽度高度
			RGB(255,255,255));
		//绘制五个角色：4 个主角 + 小魔鬼
		for (int i=0; i<roles.size(); i++)
		{
			SelectObject(hdc_loadBmp, roles[i]);
			TransparentBlt(
			hdc_memBuffer,
			31 + i * 190, 200,                    //界面上起始绘制点
			3 * UNIT_SIZE_X, 3 * UNIT_SIZE_Y,     //界面上绘制宽度高度
			hdc_loadBmp,
			0,0,                    //位图上绘制起点
			UNIT_BITMAP_SIZE_X, UNIT_BITMAP_SIZE_Y,   //位图上绘制宽度高度
			RGB(255,255,255));
		}

		//玩家箭头：可以在 4 个主角 + 小魔鬼中选择
		for (int i=0; i < MAX_ROLE_NUM; i++)
		{
			if (pointer[i] == 1)
			{
				int arrowX = 31 + i * 190 + (int)((3 * UNIT_SIZE_X - ARROW_SIZE_X) / 2);

				SelectObject(hdc_loadBmp, bmp_Arrow);
				TransparentBlt(
					hdc_memBuffer,
					arrowX, 100,
					ARROW_SIZE_X, ARROW_SIZE_Y,
					hdc_loadBmp,
					0,0,
					ARROW_SIZE_X, ARROW_SIZE_Y,
					RGB(255,255,255));
				break;
			}
		}

		//AI 箭头：可以指向 4 个主角或小魔鬼
		for (int i=0; i < MAX_ROLE_NUM; i++)
		{
			if (pointerAI[i] == 1)
			{
				int arrowX = 31 + i * 190 + (int)((3 * UNIT_SIZE_X - ARROW_SIZE_X) / 2);

				SelectObject(hdc_loadBmp, bmp_Arrow2);
				TransparentBlt(
					hdc_memBuffer,
					arrowX, 100,
					ARROW_SIZE_X, ARROW_SIZE_Y,
					hdc_loadBmp,
					0,0,
					ARROW_SIZE_X, ARROW_SIZE_Y,
					RGB(255,255,255));
				break;
			}
		}

		int playerIndex = -1;
		int aiIndex = -1;

		for (int i = 0; i < MAX_ROLE_NUM; i++)
		{
			if (pointer[i] == 1)
			{
				playerIndex = i;
				break;
			}
		}

		for (int i = 0; i < MAX_ROLE_NUM; i++)
		{
			if (pointerAI[i] == 1)
			{
				aiIndex = i;
				break;
			}
		}

		if (playerIndex >= 0)
		{
			int x = 31 + playerIndex * 190
				+ (int)((3 * UNIT_SIZE_X - ARROW_SIZE_X) / 2)
				+ ARROW_SIZE_X / 2;
			DrawSelectionLabel(hdc_memBuffer, x, 66, L"玩家", RGB(255, 220, 0));
		}

		if (aiIndex >= 0)
		{
			int x = 31 + aiIndex * 190
				+ (int)((3 * UNIT_SIZE_X - ARROW_SIZE_X) / 2)
				+ ARROW_SIZE_X / 2;
			DrawSelectionLabel(hdc_memBuffer, x, 66, L"AI", RGB(0, 180, 255));
		}
	}
	//双人选角色界面
	if (currentStage->stageID == STAGE_CHOOSE2)
	{
		//绘制选角色背景图片
		SelectObject(hdc_loadBmp, bmp_Choose);
		for (int i=0; i < BG_ROWS; i++)
		{
			for (int j=0; j < BG_COLUMNS; j++)
			{
				TransparentBlt(
				hdc_memBuffer, j * BG_CELL_WIDTH, i * BG_CELL_HEIGHT,
				BG_CELL_WIDTH, BG_CELL_HEIGHT,
				hdc_loadBmp, 0,0,
				CHOOSE_BITMAP_WIDTH, CHOOSE_BITMAP_HEIGHT,
				RGB(255, 255, 255));
			}
		}
		//绘制双人选角帮助
		SelectObject(hdc_loadBmp, bmp_ChooseHelp2);
		TransparentBlt(
			hdc_memBuffer,
			100,500,                    //界面上起始绘制点
			CHOOSEHELP2_SIZE_X, CHOOSEHELP2_SIZE_Y,    //界面上绘制宽度高度
			hdc_loadBmp,
			0,0,                    //位图上绘制起点
			CHOOSEHELP2_SIZE_X, CHOOSEHELP2_SIZE_Y,   //位图上绘制宽度高度
			RGB(255,255,255));
		//绘制五个角色：4 个主角 + 小魔鬼
		for (int i=0; i<roles.size(); i++)
		{
			SelectObject(hdc_loadBmp, roles[i]);
			TransparentBlt(
			hdc_memBuffer,
			31 + i * 190, 200,                    //界面上起始绘制点
			3 * UNIT_SIZE_X, 3 * UNIT_SIZE_Y,     //界面上绘制宽度高度
			hdc_loadBmp,
			0,0,                    //位图上绘制起点
			UNIT_BITMAP_SIZE_X, UNIT_BITMAP_SIZE_Y,   //位图上绘制宽度高度
			RGB(255,255,255));
		}

		duoRoleNum = 5;
		int roleNum = duoRoleNum;
		KeepDuoPointerInRange(pointer, pointer2, roleNum);
		KeepDuoPointerInRange(pointer2, pointer, roleNum);

		//绘制玩家1箭头
		for (int i=0; i < roleNum; i++)
		{
			if (pointer[i] == 1)
			{
				int arrowX = 31 + i * 190 + (int)((3 * UNIT_SIZE_X - ARROW_SIZE_X) / 2);

				SelectObject(hdc_loadBmp, bmp_Arrow);
				TransparentBlt(
					hdc_memBuffer,
					arrowX, 100,
					ARROW_SIZE_X, ARROW_SIZE_Y,
					hdc_loadBmp,
					0,0,
					ARROW_SIZE_X, ARROW_SIZE_Y,
					RGB(255,255,255));
				break;
			}
		}

		//绘制玩家2箭头
		for (int i=0; i < roleNum; i++)
		{
			if (pointer2[i] == 1)
			{
				int arrowX = 31 + i * 190 + (int)((3 * UNIT_SIZE_X - ARROW_SIZE_X) / 2);

				SelectObject(hdc_loadBmp, bmp_Arrow2);
				TransparentBlt(
					hdc_memBuffer,
					arrowX, 100,
					ARROW_SIZE_X, ARROW_SIZE_Y,
					hdc_loadBmp,
					0,0,
					ARROW_SIZE_X, ARROW_SIZE_Y,
					RGB(255,255,255));
				break;
			}
		}

		int p1Index = -1;
		int p2Index = -1;

		for (int i = 0; i < MAX_ROLE_NUM; i++)
		{
			if (pointer[i] == 1)
			{
				p1Index = i;
				break;
			}
		}

		for (int i = 0; i < MAX_ROLE_NUM; i++)
		{
			if (pointer2[i] == 1)
			{
				p2Index = i;
				break;
			}
		}

		if (p1Index >= 0)
		{
			int x = 31 + p1Index * 190
				+ (int)((3 * UNIT_SIZE_X - ARROW_SIZE_X) / 2)
				+ ARROW_SIZE_X / 2;
			DrawSelectionLabel(hdc_memBuffer, x, 66, L"玩家1", RGB(255, 220, 0));
		}

		if (p2Index >= 0)
		{
			int x = 31 + p2Index * 190
				+ (int)((3 * UNIT_SIZE_X - ARROW_SIZE_X) / 2)
				+ ARROW_SIZE_X / 2;
			DrawSelectionLabel(hdc_memBuffer, x, 66, L"玩家2", RGB(0, 180, 255));
		}
	}
	if (currentStage->stageID >= STAGE_1 && currentStage->stageID <= STAGE_2) //TODO：添加多个游戏场景
	{
		//绘制地图
		for (int i = 0; i < sizeof(map) / sizeof(map[0]); i++) {
			for (int j = 0; j < sizeof(map[0]) / sizeof(map[0][0]); j++) {
				if (map[i][j] == 0)
				{
					// Floor tiles are opaque: use StretchBlt so white details stay white
					// instead of being treated as the TransparentBlt color key.
					SelectObject(hdc_loadBmp, bmp_blockSeason[currentSeason]);
					StretchBlt(
						hdc_memBuffer,
						j * BG_CELL_WIDTH, i * BG_CELL_HEIGHT,
						BG_CELL_WIDTH, BG_CELL_HEIGHT,
						hdc_loadBmp,
						GetBlockTileIndex(i, j) * BLOCK_BITMAP_SIZE_X, 0,
						BLOCK_BITMAP_SIZE_X, BLOCK_BITMAP_SIZE_Y,
						SRCCOPY);
					continue;
				}

				SelectObject(hdc_loadBmp, bmp_blockSeason[currentSeason]);
				TransparentBlt(
					hdc_memBuffer,
					j * BG_CELL_WIDTH, i * BG_CELL_HEIGHT,					// 界面上起始绘制点
					BG_CELL_WIDTH, BG_CELL_HEIGHT,											// 界面上绘制宽度高度
					hdc_loadBmp,
					GetBlockTileIndex(i, j) * BLOCK_BITMAP_SIZE_X, 0,										// 位图上起始绘制点
					BLOCK_BITMAP_SIZE_X, BLOCK_BITMAP_SIZE_Y,								// 位图上绘制宽度高度
					RGB(255, 255, 255));
			}
		}
		//绘制掉落的道具
		for (int i = 0; i < sizeof(item) / sizeof(item[0]); i++)
		{
			for (int j = 0; j < sizeof(item[0]) / sizeof(item[0][0]); j++)
			{
				if (item[i][j] >= 0 && item[i][j] < ITEM_KIND_COUNT)
				{
					SelectObject(hdc_loadBmp, items[item[i][j]]);
					TransparentBlt(
						hdc_memBuffer,
						j * BG_CELL_WIDTH , i * BG_CELL_HEIGHT ,					// 界面上起始绘制点
						ITEM_WIDTH, ITEM_HEIGHT,											// 界面上绘制宽度高度
						hdc_loadBmp,
						0, 0,										// 位图上起始绘制点
						ITEM_WIDTH, ITEM_HEIGHT,	    // 位图上绘制宽度高度
						RGB(255, 255, 255));
				}
			}
		}
		//绘制泡泡
		for (int i = 0; i < (int)brickBursts.size(); i++) {
			BrickBurst* burst = brickBursts[i];
			DWORD elapsed = GetTickCount() - burst->startTime;

			if (elapsed >= 420)
				continue;

			double progress = elapsed / 420.0;
			double radius = 8.0 + 30.0 * progress;
			int piece = 6 - (int)(3 * progress);
			if (piece < 2) piece = 2;

			for (int k = 0; k < 6; ++k) {
				double angle = k * 3.1415926 / 3.0;
				int px = burst->x + (int)(cos(angle) * radius);
				int py = burst->y + (int)(sin(angle) * radius - 8.0 * progress);

				HBRUSH brush = CreateSolidBrush(RGB(220, 165, 75));
				RECT rc = { px - piece / 2, py - piece / 2, px + piece / 2, py + piece / 2 };
				FillRect(hdc_memBuffer, &rc, brush);
				DeleteObject(brush);
			}
		}

		for (int i = 0; i < bubbles.size(); i++) {
			Bubble* bubble = bubbles[i];
			SelectObject(hdc_loadBmp, bubble->img);
			TransparentBlt(
				hdc_memBuffer,
				bubble->x - 0.5 * BUBBLE_SIZE_X, bubble->y - 0.5 * BUBBLE_SIZE_Y,		// 界面上起始绘制点
				BUBBLE_SIZE_X, BUBBLE_SIZE_Y,											// 界面上绘制宽度高度
				hdc_loadBmp,
				bubble->frame_colume * BUBBLE_BITMAP_SIZE_X, 0,							// 位图上起始绘制点
				BUBBLE_BITMAP_SIZE_X, BUBBLE_BITMAP_SIZE_Y,								// 位图上绘制宽度高度
				RGB(255, 255, 255));
		}
		//绘制爆炸效果
		for (int i=0; i<explosions.size(); i++){
			Explosion* explosion = explosions[i];
			SelectObject(hdc_loadBmp, explosion->img);
			TransparentBlt(
				hdc_memBuffer,
				explosion->x - 0.5 * EXPLOSION_SIZE_X, explosion->y - 0.5 * EXPLOSION_BITMAP_SIZE_Y,  //界面上起始绘制点
				EXPLOSION_SIZE_X, EXPLOSION_BITMAP_SIZE_Y,                                            //界面上绘制宽度高度
				hdc_loadBmp,
			    0, 0,                                                                                 //位图上起始绘制点
				EXPLOSION_BITMAP_SIZE_X, EXPLOSION_BITMAP_SIZE_Y,                                     //位图上绘制宽度高度
				RGB(255, 255, 255));
		}


		// 绘制存活的人物
		for (int i = 0; i < units.size(); i++) {
			Unit* unit = units[i];

			bool drawUnit = unit->alive;
			bool deathFlash = false;
			bool hurtFlash = false;
			double deathScale = 1.0;

			if (unit->alive && IsUnitInvincible(unit))
			{
				hurtFlash = ((GetTickCount() / 70) % 2 == 0);
			}

			if (!drawUnit && unit->dying)
			{
				DWORD elapsed = GetTickCount() - unit->deathTime;
				if (elapsed < 500)
				{
					drawUnit = true;

					if (elapsed < 180)
					{
						deathFlash = ((elapsed / 35) % 2 == 0);
					}
					else
					{
						deathScale = 1.0 - 0.45 * ((elapsed - 180) / 320.0);
					}
				}
			}

			if (drawUnit)
			{
				int drawW = (int)(BATTLE_UNIT_SIZE_X * deathScale);
				int drawH = (int)(BATTLE_UNIT_SIZE_Y * deathScale);
				int drawX = unit->x - drawW / 2;
				int drawY = unit->y - drawH / 2;

				HBITMAP drawImg = unit->img;

				if (deathFlash || hurtFlash)
				{
					for (int j = 0; j < (int)roles.size() && j < (int)whiteRoles.size(); ++j)
					{
						if (roles[j] == unit->img && whiteRoles[j] != NULL)
						{
							drawImg = whiteRoles[j];
							break;
						}
					}
				}

				SelectObject(hdc_loadBmp, drawImg);
				TransparentBlt(
					hdc_memBuffer,
					drawX, drawY,
					drawW, drawH,
					hdc_loadBmp,
					UNIT_BITMAP_SIZE_X * unit->frame_column + INTERVAL_X * unit->frame_column, UNIT_BITMAP_SIZE_Y * unit->frame_row + INTERVAL_Y * unit->frame_row,
					UNIT_BITMAP_SIZE_X, UNIT_BITMAP_SIZE_Y,
					RGB(255, 255, 255)
				);

				if (unit->alive)
				{
					DrawUnitStatusEffects(hdc_memBuffer, unit);
				}
			}
		}
	}
	//绘制单人模式侧栏
	DrawGameHud(hdc_memBuffer, hdc_loadBmp);
	//绘制游戏胜利界面
	DrawResultScreen(hdc_memBuffer, hdc_loadBmp);
	DrawPauseMenu(hdc_memBuffer, hdc_loadBmp);


	// 绘制按钮到缓存

	for (int i = 0; i < buttons.size(); i++)
	{
		Button* button = buttons[i];
		if (button->visible)
		{
			SelectObject(hdc_loadBmp, button->img);
			TransparentBlt(
				hdc_memBuffer, button->x, button->y,
				button->width, button->height,
				hdc_loadBmp, 0, 0, button->width, button->height,
				RGB(255, 255, 255)
			);
		}
	}


	// 最后将所有的信息绘制到屏幕上
	BitBlt(hdc_window, 0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, hdc_memBuffer, 0, 0, SRCCOPY);

	// 回收资源所占的内存（非常重要）
	SelectObject(hdc_memBuffer, oldMemBmp);
	DeleteObject(blankBmp);
	DeleteDC(hdc_memBuffer);
	DeleteDC(hdc_loadBmp);

	// 结束绘制
	EndPaint(hWnd, &ps);
}



// 初始化背景函数
const double SFX_PI = 3.14159265358979323846;
vector<BYTE> sfxExplosionWav;
vector<BYTE> sfxDeathWav;
vector<BYTE> sfxVictoryWav;
vector<BYTE> sfxDefeatWav;
vector<BYTE> sfxPlaceWav;
vector<BYTE> sfxPickupWav;
vector<BYTE> sfxHurtWav;
vector<BYTE> sfxShieldWav;
vector<BYTE> sfxShieldBreakWav;
vector<BYTE> sfxReviveWav;
vector<BYTE> sfxFreezeWav;
vector<BYTE> sfxFinalWav;
bool sfxReady = false;

short MakeSfxSample(double value)
{
	double scaled = value * 32767.0;
	if (scaled > 32767.0) scaled = 32767.0;
	if (scaled < -32768.0) scaled = -32768.0;
	return (short)scaled;
}

vector<BYTE> BuildWav(const vector<short>& samples, int sampleRate)
{
	DWORD dataSize = (DWORD)(samples.size() * sizeof(short));
	vector<BYTE> wav(44 + dataSize);

	auto write32 = [&](int offset, DWORD value)
	{
		memcpy(&wav[offset], &value, 4);
	};
	auto write16 = [&](int offset, WORD value)
	{
		memcpy(&wav[offset], &value, 2);
	};

	memcpy(&wav[0], "RIFF", 4);
	write32(4, 36 + dataSize);
	memcpy(&wav[8], "WAVE", 4);
	memcpy(&wav[12], "fmt ", 4);
	write32(16, 16);
	write16(20, 1);
	write16(22, 1);
	write32(24, (DWORD)sampleRate);
	write32(28, (DWORD)(sampleRate * 2));
	write16(32, 2);
	write16(34, 16);
	memcpy(&wav[36], "data", 4);
	write32(40, dataSize);
	memcpy(&wav[44], samples.data(), dataSize);

	return wav;
}

void EnsureSoundEffects()
{
	if (sfxReady) return;

	const int sampleRate = 22050;
	const double twoPi = 2.0 * SFX_PI;

	// Explosion: decaying white noise + low thump.
	vector<short> explosionSamples((int)(sampleRate * 0.22));
	unsigned int seed = 0x12345678u;
	for (int i = 0; i < (int)explosionSamples.size(); ++i)
	{
		double t = i / (double)sampleRate;
		seed = seed * 1664525u + 1013904223u;
		double noise = ((seed >> 8) & 0xFFFF) / 32767.5 - 1.0;
		double env = exp(-t * 16.0);
		double thump = sin(twoPi * 85.0 * t) * exp(-t * 20.0);
		double value = (noise * 0.55 * env + thump * 0.45) * 0.95;
		explosionSamples[i] = MakeSfxSample(value);
	}

	// Death: falling tone with a soft sub-octave.
	vector<short> deathSamples((int)(sampleRate * 0.42));
	double phase = 0.0;
	for (int i = 0; i < (int)deathSamples.size(); ++i)
	{
		double t = i / (double)sampleRate;
		double progress = t / 0.42;
		double frequency = 700.0 - 560.0 * progress;
		phase += twoPi * frequency / sampleRate;
		double env = exp(-t * 3.2);
		double value = (sin(phase) * 0.6 + sin(phase * 0.5) * 0.25) * env * 0.9;
		deathSamples[i] = MakeSfxSample(value);
	}

	// Victory: short rising arpeggio C5-E5-G5-C6 followed by a small chord.
	vector<short> victorySamples((int)(sampleRate * 1.05));
	const double notes[4] = { 523.25, 659.25, 783.99, 1046.50 };
	for (int i = 0; i < (int)victorySamples.size(); ++i)
	{
		double t = i / (double)sampleRate;
		double value = 0.0;

		if (t < 0.72)
		{
			int noteIndex = (int)(t / 0.18);
			if (noteIndex > 3) noteIndex = 3;
			double local = t - noteIndex * 0.18;
			double env = exp(-local * 4.5);
			value = (sin(twoPi * notes[noteIndex] * local) * 0.6 +
				sin(twoPi * notes[noteIndex] * 2.0 * local) * 0.15) * env;
		}
		else
		{
			double tail = t - 0.72;
			double env = exp(-tail * 3.5);
			for (int k = 0; k < 4; ++k)
				value += sin(twoPi * notes[k] * tail) * 0.16;
			value *= env;
		}

		victorySamples[i] = MakeSfxSample(value * 0.4);
	}

	// Defeat: descending A4-F4-D4-A3 phrase with a low ending note.
	vector<short> defeatSamples((int)(sampleRate * 1.15));
	const double defeatNotes[4] = { 440.00, 349.23, 293.66, 220.00 };
	for (int i = 0; i < (int)defeatSamples.size(); ++i)
	{
		double t = i / (double)sampleRate;
		double value = 0.0;

		if (t < 0.72)
		{
			int noteIndex = (int)(t / 0.18);
			if (noteIndex > 3) noteIndex = 3;
			double local = t - noteIndex * 0.18;
			double env = exp(-local * 4.0);
			value = (sin(twoPi * defeatNotes[noteIndex] * local) * 0.55 +
				sin(twoPi * defeatNotes[noteIndex] * 0.5 * local) * 0.20) * env;
		}
		else
		{
			double tail = t - 0.72;
			double env = exp(-tail * 2.8);
			value = (sin(twoPi * 220.0 * tail) * 0.40 +
				sin(twoPi * 110.0 * tail) * 0.22) * env;
		}

		defeatSamples[i] = MakeSfxSample(value * 0.55);
	}

	// Place bubble: short rising "pop" chirp.
	vector<short> placeSamples((int)(sampleRate * 0.13));
	double placePhase = 0.0;
	for (int i = 0; i < (int)placeSamples.size(); ++i)
	{
		double t = i / (double)sampleRate;
		double progress = t / 0.13;
		double frequency = 420.0 + 380.0 * progress;
		placePhase += twoPi * frequency / sampleRate;
		double env = exp(-t * 18.0);
		double value = (sin(placePhase) * 0.65 + sin(placePhase * 2.0) * 0.14) * env * 0.6;
		placeSamples[i] = MakeSfxSample(value);
	}

	// Pickup: bright two-note chime.
	vector<short> pickupSamples((int)(sampleRate * 0.22));
	const double pickupNotes[2] = { 880.0, 1318.5 };
	for (int i = 0; i < (int)pickupSamples.size(); ++i)
	{
		double t = i / (double)sampleRate;
		int idx = (t < 0.09) ? 0 : 1;
		double local = (idx == 0) ? t : (t - 0.09);
		double env = exp(-local * 12.0) * (idx == 0 ? 0.8 : 1.0);
		double value = sin(twoPi * pickupNotes[idx] * local) * env * 0.5;
		pickupSamples[i] = MakeSfxSample(value);
	}

	// Hurt: short falling buzz with a bit of noise.
	vector<short> hurtSamples((int)(sampleRate * 0.20));
	double hurtPhase = 0.0;
	unsigned int hurtSeed = 0x51A7C3u;
	for (int i = 0; i < (int)hurtSamples.size(); ++i)
	{
		double t = i / (double)sampleRate;
		double progress = t / 0.20;
		double frequency = 290.0 - 190.0 * progress;
		hurtPhase += twoPi * frequency / sampleRate;
		hurtSeed = hurtSeed * 1664525u + 1013904223u;
		double noise = ((hurtSeed >> 8) & 0xFFFF) / 32767.5 - 1.0;
		double env = exp(-t * 10.0);
		double value = (sin(hurtPhase) * 0.55 + noise * 0.25) * env * 0.75;
		hurtSamples[i] = MakeSfxSample(value);
	}

	// Shield activate: rising energy shimmer.
	vector<short> shieldSamples((int)(sampleRate * 0.32));
	double shieldPhase = 0.0;
	for (int i = 0; i < (int)shieldSamples.size(); ++i)
	{
		double t = i / (double)sampleRate;
		double progress = t / 0.32;
		double frequency = 520.0 + 620.0 * progress;
		shieldPhase += twoPi * frequency / sampleRate;
		double env = (1.0 - exp(-t * 45.0)) * exp(-t * 5.0);
		double value = (sin(shieldPhase) * 0.55 + sin(shieldPhase * 2.0) * 0.16) * env * 0.55;
		shieldSamples[i] = MakeSfxSample(value);
	}

	// Shield break: falling crack + noise.
	vector<short> shieldBreakSamples((int)(sampleRate * 0.22));
	double breakPhase = 0.0;
	unsigned int breakSeed = 0x2C9B41u;
	for (int i = 0; i < (int)shieldBreakSamples.size(); ++i)
	{
		double t = i / (double)sampleRate;
		double progress = t / 0.22;
		double frequency = 900.0 - 640.0 * progress;
		breakPhase += twoPi * frequency / sampleRate;
		breakSeed = breakSeed * 1664525u + 1013904223u;
		double noise = ((breakSeed >> 8) & 0xFFFF) / 32767.5 - 1.0;
		double env = exp(-t * 9.0);
		double value = (sin(breakPhase) * 0.42 + noise * 0.35) * env * 0.7;
		shieldBreakSamples[i] = MakeSfxSample(value);
	}

	// Revive: short rising C5-E5-G5 chime with sparkle tail.
	vector<short> reviveSamples((int)(sampleRate * 0.55));
	const double reviveNotes[3] = { 523.25, 659.25, 783.99 };
	for (int i = 0; i < (int)reviveSamples.size(); ++i)
	{
		double t = i / (double)sampleRate;
		double value = 0.0;
		if (t < 0.42)
		{
			int idx = (int)(t / 0.14);
			if (idx > 2) idx = 2;
			double local = t - idx * 0.14;
			double env = exp(-local * 5.0);
			value = (sin(twoPi * reviveNotes[idx] * local) * 0.6 +
				sin(twoPi * reviveNotes[idx] * 2.0 * local) * 0.15) * env;
		}
		else
		{
			double tail = t - 0.42;
			double env = exp(-tail * 6.0);
			value = (sin(twoPi * 1046.5 * tail) * 0.5 + sin(twoPi * 783.99 * tail) * 0.25) * env;
		}
		reviveSamples[i] = MakeSfxSample(value * 0.55);
	}

	// Freeze: icy high shimmer with slow tremolo.
	vector<short> freezeSamples((int)(sampleRate * 0.28));
	double freezePhase = 0.0;
	for (int i = 0; i < (int)freezeSamples.size(); ++i)
	{
		double t = i / (double)sampleRate;
		double progress = t / 0.28;
		double frequency = 1500.0 - 500.0 * progress;
		freezePhase += twoPi * frequency / sampleRate;
		double env = (1.0 - exp(-t * 60.0)) * exp(-t * 7.0);
		double tremolo = 0.75 + 0.25 * sin(twoPi * 28.0 * t);
		double value = (sin(freezePhase) * 0.45 + sin(freezePhase * 1.5) * 0.12) * env * tremolo * 0.5;
		freezeSamples[i] = MakeSfxSample(value);
	}

	// Final countdown: two short warning beeps (660Hz then 880Hz).
	vector<short> finalSamples((int)(sampleRate * 0.42));
	for (int i = 0; i < (int)finalSamples.size(); ++i)
	{
		double t = i / (double)sampleRate;
		double noteFreq = 0.0;
		double local = 0.0;
		if (t < 0.18)
		{
			noteFreq = 660.0;
			local = t;
		}
		else if (t < 0.36)
		{
			noteFreq = 880.0;
			local = t - 0.18;
		}
		double value = 0.0;
		if (noteFreq > 0.0)
		{
			double env = (1.0 - exp(-local * 90.0)) * exp(-local * 10.0);
			value = (sin(twoPi * noteFreq * local) * 0.6 +
				sin(twoPi * noteFreq * 2.0 * local) * 0.15) * env * 0.5;
		}
		finalSamples[i] = MakeSfxSample(value);
	}

	sfxExplosionWav = BuildWav(explosionSamples, sampleRate);
	sfxDeathWav = BuildWav(deathSamples, sampleRate);
	sfxVictoryWav = BuildWav(victorySamples, sampleRate);
	sfxDefeatWav = BuildWav(defeatSamples, sampleRate);
	sfxPlaceWav = BuildWav(placeSamples, sampleRate);
	sfxPickupWav = BuildWav(pickupSamples, sampleRate);
	sfxHurtWav = BuildWav(hurtSamples, sampleRate);
	sfxShieldWav = BuildWav(shieldSamples, sampleRate);
	sfxShieldBreakWav = BuildWav(shieldBreakSamples, sampleRate);
	sfxReviveWav = BuildWav(reviveSamples, sampleRate);
	sfxFreezeWav = BuildWav(freezeSamples, sampleRate);
	sfxFinalWav = BuildWav(finalSamples, sampleRate);
	sfxReady = true;
}

void PlaySfxBuffer(const vector<BYTE>& wav)
{
	if (wav.empty()) return;
	PlaySoundA(reinterpret_cast<LPCSTR>(wav.data()), NULL,
		SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
}

void PlayExplosionSound()
{
	EnsureSoundEffects();
	PlaySfxBuffer(sfxExplosionWav);
}

void PlayDeathSound()
{
	EnsureSoundEffects();
	PlaySfxBuffer(sfxDeathWav);
}

void PlayVictorySound()
{
	EnsureSoundEffects();
	PlaySfxBuffer(sfxVictoryWav);
}

void PlayDefeatSound()
{
	EnsureSoundEffects();
	PlaySfxBuffer(sfxDefeatWav);
}

void PlayPlaceSound()
{
	EnsureSoundEffects();
	PlaySfxBuffer(sfxPlaceWav);
}

void PlayPickupSound()
{
	EnsureSoundEffects();
	PlaySfxBuffer(sfxPickupWav);
}

void PlayHurtSound()
{
	EnsureSoundEffects();
	PlaySfxBuffer(sfxHurtWav);
}

void PlayShieldSound()
{
	EnsureSoundEffects();
	PlaySfxBuffer(sfxShieldWav);
}

void PlayShieldBreakSound()
{
	EnsureSoundEffects();
	PlaySfxBuffer(sfxShieldBreakWav);
}

void PlayReviveSound()
{
	EnsureSoundEffects();
	PlaySfxBuffer(sfxReviveWav);
}

void PlayFreezeSound()
{
	EnsureSoundEffects();
	PlaySfxBuffer(sfxFreezeWav);
}

void PlayFinalCountdownSound()
{
	EnsureSoundEffects();
	PlaySfxBuffer(sfxFinalWav);
}

HBITMAP CreateWhiteSilhouette(HWND hWnd, HBITMAP src)
{
	if (src == NULL) return NULL;

	BITMAP bm;
	if (!GetObject(src, sizeof(bm), &bm)) return NULL;

	HDC hdcWindow = GetDC(hWnd);
	HDC hdcSrc = CreateCompatibleDC(hdcWindow);
	HDC hdcDst = CreateCompatibleDC(hdcWindow);

	BITMAPINFO bi;
	ZeroMemory(&bi, sizeof(bi));
	bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
	bi.bmiHeader.biWidth = bm.bmWidth;
	bi.bmiHeader.biHeight = -bm.bmHeight;
	bi.bmiHeader.biPlanes = 1;
	bi.bmiHeader.biBitCount = 32;
	bi.bmiHeader.biCompression = BI_RGB;

	void* bits = NULL;
	HBITMAP dst = CreateDIBSection(hdcWindow, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
	if (dst == NULL || bits == NULL)
	{
		DeleteDC(hdcSrc);
		DeleteDC(hdcDst);
		ReleaseDC(hWnd, hdcWindow);
		return NULL;
	}

	HBITMAP oldSrc = (HBITMAP)SelectObject(hdcSrc, src);
	HBITMAP oldDst = (HBITMAP)SelectObject(hdcDst, dst);

	BitBlt(hdcDst, 0, 0, bm.bmWidth, bm.bmHeight, hdcSrc, 0, 0, SRCCOPY);
	GdiFlush();

	unsigned char* pixels = (unsigned char*)bits;
	int pixelCount = bm.bmWidth * bm.bmHeight;

	for (int i = 0; i < pixelCount; ++i)
	{
		unsigned char* p = pixels + i * 4;
		if (!(p[0] == 255 && p[1] == 255 && p[2] == 255))
		{
			// BGR = 235,255,255 -> RGB(255,255,235), a bright near-white.
			// Pure white is left untouched and stays the transparency key.
			p[0] = 235;
			p[1] = 255;
			p[2] = 255;
		}
	}

	SelectObject(hdcSrc, oldSrc);
	SelectObject(hdcDst, oldDst);
	DeleteDC(hdcSrc);
	DeleteDC(hdcDst);
	ReleaseDC(hWnd, hdcWindow);

	return dst;
}

void CreateDeathSilhouettes(HWND hWnd)
{
	if (!whiteRoles.empty()) return;

	for (int i = 0; i < (int)roles.size(); ++i)
	{
		whiteRoles.push_back(CreateWhiteSilhouette(hWnd, roles[i]));
	}
}

HBITMAP InitBackGround(HWND hWnd, HBITMAP bmp_src) {

	srand(time(NULL));
	HDC hdc_window = GetDC(hWnd);
	HDC hdc_memBuffer = CreateCompatibleDC(hdc_window);
	HDC hdc_loadBmp = CreateCompatibleDC(hdc_window);

	HBITMAP	bmp_output = CreateCompatibleBitmap(hdc_window, WINDOW_WIDTH, WINDOW_HEIGHT);
	HBITMAP oldBuffer = (HBITMAP)SelectObject(hdc_memBuffer, bmp_output);
	HBITMAP oldSrc = (HBITMAP)SelectObject(hdc_loadBmp, bmp_src);

	for (int i = 0; i < BG_ROWS; i++) {

		int src_row = 1;
		if (i >= BG_ROWS_SKY)
			src_row = 0;

		for (int j = 0; j < BG_COLUMNS; j++) {
			int src_column = rand() % BG_SRC_COUNT;

			TransparentBlt(
				hdc_memBuffer, j * BG_CELL_WIDTH, i * BG_CELL_HEIGHT,
				BG_CELL_WIDTH, BG_CELL_HEIGHT,
				hdc_loadBmp, src_column * BG_CELL_WIDTH, src_row * BG_CELL_HEIGHT,
				BG_CELL_WIDTH, BG_CELL_HEIGHT,
				RGB(255, 255, 255)
			);

		}
	}

	SelectObject(hdc_memBuffer, oldBuffer);
	SelectObject(hdc_loadBmp, oldSrc);
	DeleteDC(hdc_memBuffer);
	DeleteDC(hdc_loadBmp);
	ReleaseDC(hWnd, hdc_window);

	return bmp_output;
}

int ClampColorValue(int value)
{
	if (value < 0) return 0;
	if (value > 255) return 255;
	return value;
}

COLORREF SeasonFloorColor(COLORREF color, int season)
{
	int r = GetRValue(color);
	int g = GetGValue(color);
	int b = GetBValue(color);
	int nr = r, ng = g, nb = b;

	if (season == 0)
	{
		// spring grass: lighter yellow-green, so the dark green palm leaves stand out
		nr = 40 + (int)(r * 0.40);
		ng = 70 + (int)(g * 0.95);
		nb = 30 + (int)(b * 0.45);
	}
	else if (season == 2)
	{
		// autumn leaves
		nr = (int)(r * 1.10);
		ng = (int)(g * 0.65);
		nb = (int)(b * 0.30);
	}
	else if (season == 3)
	{
		// winter snow: slightly blue-gray floor, so the frosted leaves stand out
		nr = 215 + (int)((r - 214) * 1.20);
		ng = 230 + (int)((g - 166) * 0.90);
		nb = 245 + (int)((b - 82) * 0.20);
	}

	return RGB(ClampColorValue(nr), ClampColorValue(ng), ClampColorValue(nb));
}

COLORREF SeasonBlockPixel(COLORREF color, int tile, int season)
{
	if (season == 1) return color;

	int r = GetRValue(color);
	int g = GetGValue(color);
	int b = GetBValue(color);

	// Slots 0~3 are four floor variants.
	if (tile < FLOOR_VARIANT_COUNT)
	{
		return SeasonFloorColor(color, season);
	}

	// Slot 4: wooden crate keeps its original colors.
	if (tile == 4)
	{
		return color;
	}

	// Slot 5: palm tree.
	if (tile == 5)
	{
		bool isSand = (r > 200 && g > 140 && b < 150 && r > g && g > b);
		if (isSand)
		{
			return SeasonFloorColor(color, season);
		}

		bool isLeaf = (g > r + 30 && g > b + 30);
		if (isLeaf)
		{
			if (season == 0)
			{
				// dark green leaves against the light spring grass
				return RGB(ClampColorValue((int)(r * 0.70)),
					ClampColorValue((int)(g * 0.62)),
					ClampColorValue((int)(b * 0.70)));
			}
			if (season == 2)
			{
				// dark red-brown leaves against the orange autumn ground
				return RGB(ClampColorValue((int)(g * 0.70)),
					ClampColorValue((int)(g * 0.28)),
					0);
			}
			if (season == 3)
			{
				// blue-gray frosted leaves against the snow floor
				return RGB(ClampColorValue(110 + g / 3),
					ClampColorValue(145 + g / 3),
					ClampColorValue(170 + g / 4));
			}
		}

		return color;
	}

	// Slot 6: water / ice.
	if (tile == 6)
	{
		if (season == 0)
		{
			return RGB(ClampColorValue((int)(r * 0.85)), g, b);
		}
		if (season == 2)
		{
			return RGB(ClampColorValue((int)(r * 0.60)),
				ClampColorValue((int)(g * 0.95)),
				ClampColorValue((int)(b * 0.85)));
		}
		if (season == 3)
		{
			// Solid ice blocks must stand out from the pale snow floor.
			return RGB(ClampColorValue(60 + b / 4),
				ClampColorValue(110 + b / 3),
				ClampColorValue(160 + b / 3));
		}
	}

	return color;
}

void DrawFloorDetails(HDC hdc, int slot, int season)
{
	int baseX = slot * BLOCK_BITMAP_SIZE_X;
	int x, y;

	if (season == 0)
	{
		// spring: grass blades
		HPEN pen = CreatePen(PS_SOLID, 1, RGB(35, 105, 25));
		HPEN oldPen = (HPEN)SelectObject(hdc, pen);
		for (int i = 0; i < 6; i++)
		{
			x = baseX + 3 + rand() % 30;
			y = 5 + rand() % 28;
			MoveToEx(hdc, x, y, NULL);
			LineTo(hdc, x - 1, y - 3);
			MoveToEx(hdc, x, y, NULL);
			LineTo(hdc, x + 2, y - 2);
		}
		SelectObject(hdc, oldPen);
		DeleteObject(pen);

		// spring: small flowers
		for (int i = 0; i < 3; i++)
		{
			x = baseX + 3 + rand() % 32;
			y = 3 + rand() % 32;
			COLORREF colors[3] = { RGB(255, 245, 170), RGB(255, 180, 210), RGB(255, 255, 255) };
			COLORREF color = colors[rand() % 3];
			HBRUSH brush = CreateSolidBrush(color);
			HPEN pen = CreatePen(PS_SOLID, 1, color);
			HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, brush);
			HPEN oldPen = (HPEN)SelectObject(hdc, pen);
			Ellipse(hdc, x, y, x + 3, y + 3);
			SelectObject(hdc, oldBrush);
			SelectObject(hdc, oldPen);
			DeleteObject(brush);
			DeleteObject(pen);
		}
	}
	else if (season == 1)
	{
		// summer: pebbles and small shells
		for (int i = 0; i < 7; i++)
		{
			x = baseX + 3 + rand() % 31;
			y = 3 + rand() % 32;
			COLORREF colors[3] = { RGB(255, 245, 210), RGB(175, 125, 65), RGB(240, 205, 145) };
			COLORREF color = colors[rand() % 3];
			HBRUSH brush = CreateSolidBrush(color);
			HPEN pen = CreatePen(PS_SOLID, 1, color);
			HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, brush);
			HPEN oldPen = (HPEN)SelectObject(hdc, pen);
			int w = 2 + rand() % 3;
			int h = 1 + rand() % 2;
			Ellipse(hdc, x, y, x + w, y + h);
			SelectObject(hdc, oldBrush);
			SelectObject(hdc, oldPen);
			DeleteObject(brush);
			DeleteObject(pen);
		}
	}
	else if (season == 2)
	{
		// autumn: fallen leaves
		for (int i = 0; i < 7; i++)
		{
			x = baseX + 3 + rand() % 31;
			y = 3 + rand() % 31;
			COLORREF colors[4] = { RGB(255, 210, 70), RGB(190, 70, 20), RGB(240, 140, 30), RGB(140, 60, 20) };
			COLORREF color = colors[rand() % 4];
			HBRUSH brush = CreateSolidBrush(color);
			HPEN pen = CreatePen(PS_SOLID, 1, color);
			HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, brush);
			HPEN oldPen = (HPEN)SelectObject(hdc, pen);
			int w = 3 + rand() % 2;
			int h = 2 + rand() % 2;
			Ellipse(hdc, x, y, x + w, y + h);
			SelectObject(hdc, oldBrush);
			SelectObject(hdc, oldPen);
			DeleteObject(brush);
			DeleteObject(pen);
		}
	}
	else
	{
		// winter: snow mounds and ice cracks
		for (int i = 0; i < 5; i++)
		{
			x = baseX + 3 + rand() % 31;
			y = 3 + rand() % 31;
			HBRUSH brush = CreateSolidBrush(RGB(255, 255, 255));
			HPEN pen = CreatePen(PS_SOLID, 1, RGB(255, 255, 255));
			HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, brush);
			HPEN oldPen = (HPEN)SelectObject(hdc, pen);
			Ellipse(hdc, x, y, x + 4, y + 2);
			SelectObject(hdc, oldBrush);
			SelectObject(hdc, oldPen);
			DeleteObject(brush);
			DeleteObject(pen);
		}

		HPEN pen = CreatePen(PS_SOLID, 1, RGB(165, 205, 235));
		HPEN oldPen = (HPEN)SelectObject(hdc, pen);
		for (int i = 0; i < 3; i++)
		{
			x = baseX + 4 + rand() % 28;
			y = 5 + rand() % 28;
			MoveToEx(hdc, x, y, NULL);
			LineTo(hdc, x + 3, y + 1);
			LineTo(hdc, x + 5, y);
		}
		SelectObject(hdc, oldPen);
		DeleteObject(pen);
	}
}

HBITMAP CreateSeasonBlockBitmap(HWND hWnd, HBITMAP src, int season)
{
	HDC hdcWindow = GetDC(hWnd);
	HDC hdcSrc = CreateCompatibleDC(hdcWindow);
	HDC hdcDst = CreateCompatibleDC(hdcWindow);

	const int width = BLOCK_BITMAP_SIZE_X * SEASON_TILE_COUNT;
	const int height = BLOCK_BITMAP_SIZE_Y;

	HBITMAP dst = CreateCompatibleBitmap(hdcWindow, width, height);
	HBITMAP oldSrc = (HBITMAP)SelectObject(hdcSrc, src);
	HBITMAP oldDst = (HBITMAP)SelectObject(hdcDst, dst);

	// Four floor variants come from source tile 0.
	for (int i = 0; i < FLOOR_VARIANT_COUNT; i++)
	{
		BitBlt(hdcDst, i * BLOCK_BITMAP_SIZE_X, 0, BLOCK_BITMAP_SIZE_X, BLOCK_BITMAP_SIZE_Y,
			hdcSrc, 0, 0, SRCCOPY);
	}

	// Crate, palm and water come from source tiles 1, 2, 3.
	BitBlt(hdcDst, 4 * BLOCK_BITMAP_SIZE_X, 0, BLOCK_BITMAP_SIZE_X, BLOCK_BITMAP_SIZE_Y,
		hdcSrc, 1 * BLOCK_BITMAP_SIZE_X, 0, SRCCOPY);
	BitBlt(hdcDst, 5 * BLOCK_BITMAP_SIZE_X, 0, BLOCK_BITMAP_SIZE_X, BLOCK_BITMAP_SIZE_Y,
		hdcSrc, 2 * BLOCK_BITMAP_SIZE_X, 0, SRCCOPY);
	BitBlt(hdcDst, 6 * BLOCK_BITMAP_SIZE_X, 0, BLOCK_BITMAP_SIZE_X, BLOCK_BITMAP_SIZE_Y,
		hdcSrc, 3 * BLOCK_BITMAP_SIZE_X, 0, SRCCOPY);

	GdiFlush();

	for (int y = 0; y < height; y++)
	{
		for (int x = 0; x < width; x++)
		{
			int tile = x / BLOCK_BITMAP_SIZE_X;
			COLORREF oldColor = GetPixel(hdcDst, x, y);
			COLORREF newColor = SeasonBlockPixel(oldColor, tile, season);
			if (newColor != oldColor)
			{
				SetPixel(hdcDst, x, y, newColor);
			}
		}
	}

	// Add season-specific detail to every floor variant.
	for (int i = 0; i < FLOOR_VARIANT_COUNT; i++)
	{
		DrawFloorDetails(hdcDst, i, season);
	}

	SelectObject(hdcSrc, oldSrc);
	SelectObject(hdcDst, oldDst);
	DeleteDC(hdcSrc);
	DeleteDC(hdcDst);
	ReleaseDC(hWnd, hdcWindow);

	return dst;
}

void InitSeasonBlockBitmaps(HWND hWnd)
{
	for (int season = 0; season < SEASON_COUNT; season++)
	{
		bmp_blockSeason[season] = CreateSeasonBlockBitmap(hWnd, bmp_block, season);
	}
}
