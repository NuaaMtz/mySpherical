//Geant4 头文件
#include "G4SystemOfUnits.hh"
#include "G4Material.hh"
#include "G4Sphere.hh"
#include "G4LogicalVolume.hh"
#include "G4ThreeVector.hh"
#include "G4PVPlacement.hh"
#include "G4PVParameterised.hh"
#include "G4VisAttributes.hh"
#include "G4NistManager.hh"
#include "G4Box.hh"
//用户自定义头文件
#include "DetectorConstruction.hh"
#include "SphericalParameterisation.hh"
  #include <random>
  #include <algorithm>


DetectorConstruction::DetectorConstruction() : World_log(0), World_phys(0) {}

DetectorConstruction::~DetectorConstruction() {}

G4VPhysicalVolume* DetectorConstruction::Construct() 
{
  //获取材料管理器
  G4NistManager* nist_manager = G4NistManager::Instance();
  auto water  = nist_manager->FindOrBuildMaterial("G4_WATER");

  //
  //世界体
  //

  // G4Sphere* World = new G4Sphere("World", 0.*CLHEP::cm, 100.*CLHEP::cm, 0.*CLHEP::deg, 360.*CLHEP::deg, 0.*CLHEP::deg, 180.*CLHEP::deg);

  G4Box* World=new G4Box("World",0.2*m,0.2*m,0.2*m);
  World_log = new G4LogicalVolume(World, water, "World_log", 0, 0, 0);   //G4LogicalVolume* (固体, 材料, 名称)
  
  //将世界体设置为不可见
  // G4VisAttributes* w_vis = new G4VisAttributes();
  // w_vis->SetColor(1, 0, 0);
  // w_vis->SetVisibility(false);
  // w_vis->SetForceSolid(false);
  // World_log->SetVisAttributes(w_vis);
  
  //放置世界体
  World_phys = new G4PVPlacement(0, G4ThreeVector(0,0,0), World_log, "World_phys", 0, false, 0, false);

  //
  //参数化体
  //

  //将传递给参数化的球体（此处给出的尺寸是任意的，因为参数化会修改它）
  //! 这里的意思是，任意设置一个g4默认球，然后后面调用自定义类修改它
  G4Sphere* ParameterisedSphere = new G4Sphere("ParameterisedSphere", 0.*CLHEP::cm, 5.*CLHEP::cm, 0.*CLHEP::deg, 360.*CLHEP::deg, 0.*CLHEP::deg, 180.*CLHEP::deg);

  //参数化体的逻辑体，在此处指定材料
  G4LogicalVolume* ParameterisedSphereLogical = new G4LogicalVolume(ParameterisedSphere, water, "ParameterisedSphere_log", 0, 0, 0);

  //SphericalParameterisation 构造函数参数：起始半径、终止半径、径向厚度、起始φ、终止φ、Δφ、起始θ、终止θ、Δθ
  //也可以只提供前三个参数（仅参数化径向），此时φ和θ将分别默认为 0-360° 和 0-180°
  //! 真正构造的球，是半球
  //! 这个球分层
  /**
   * @brief Creates a new SphericalParameterisation object with specified parameters.
   *
   * @param 3*cm         Inner radius of the spherical shell.
   * @param 5*cm         Outer radius of the spherical shell.
   * @param (5-3)*cm     Thickness of the spherical shell (outer - inner radius).
   * @param 0*degree     Starting polar angle (theta) in degrees.
   * @param 180*degree   Ending polar angle (theta) in degrees.
   * @param 10*degree    Step size for polar angle (theta) in degrees.
   * @param 0*degree     Starting azimuthal angle (phi) in degrees.
   * @param 180*degree   Ending azimuthal angle (phi) in degrees.
   * @param 45*degree    Step size for azimuthal angle (phi) in degrees.
   *
   * 其中，3*cm 和 5*cm 分别表示球壳的内半径和外半径，(5-3)*cm 表示厚度。
   * 0*degree 到 180*degree 是极角（theta）的范围，10*degree 是极角步长。
   * 0*degree 到 180*degree 是方位角（phi）的范围，45*degree 是方位角步长。
   */
  SphericalParameterisation* SphericalParam = new SphericalParameterisation(10*cm,13*cm,(13-10)*cm,0*degree,360*degree,10*degree,0*degree,180*degree,45*degree);

  //设置参数化的安全间距参数（相邻体素之间的间隙，防止几何重叠，如有问题可调整这些值）
  SphericalParam->SetRadiusSafety(1e-3*nm);
  SphericalParam->SetThetaSafety(0);
  SphericalParam->SetPhiSafety(0);

  //! 设置跳过的物体的copynumber以及材料
// std::vector<int> skipVoxe={1}; // 外层的前10个体素


  // 计算体素总数
  int nCopies = SphericalParam->GetCopyNumber();
  // 生成所有体素编号
  std::vector<int> allVoxels(nCopies);
  std::iota(allVoxels.begin(), allVoxels.end(), 0);

  // 随机打乱
  std::random_device rd;
  std::mt19937 gen(rd());
  std::shuffle(allVoxels.begin(), allVoxels.end(), gen);

  // 取前20个
  std::vector<int> skipVoxe(allVoxels.begin(), allVoxels.begin() + std::min(20, nCopies));
  SphericalParam->SetSkipVoxe(skipVoxe);
  auto vacuum = nist_manager->FindOrBuildMaterial("G4_Galactic");
  SphericalParam->SetVacuumMaterial(vacuum);// 本身默认为真空

  // //设置参数化体的颜色为白色，以线框模式显示
  G4VisAttributes* param_vis = new G4VisAttributes();
  param_vis->SetColor(1, 0, 0.3);
  param_vis->SetVisibility(true);
  param_vis->SetForceSolid(true);
  ParameterisedSphereLogical->SetVisAttributes(param_vis);

  //! 放置参数化体
  SphericalParam->Place("SphericalParameterisation", ParameterisedSphereLogical, World_log);

  //调用此函数可打印每个参数化分段的信息
  SphericalParam->PrintComputeDimensions();

  return World_phys;
}
