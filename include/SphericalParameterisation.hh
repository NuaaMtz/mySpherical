#pragma once

//前向声明
#include <G4Types.hh>
class G4Sphere;
class G4Trd;
class G4Trap;
class G4Cons;
class G4Orb;
class G4Ellipsoid;
class G4Torus;
class G4Para;
class G4Hype;
class G4Tubs;
class G4Polycone;
class G4Polyhedra;
class G4LogicalVolume;
//Geant4 头文件
#include "globals.hh"
#include "G4SystemOfUnits.hh"
#include "G4VPVParameterisation.hh"
#include <vector>

class SphericalParameterisation : public G4VPVParameterisation 
{

  public:

    //构造函数
    SphericalParameterisation(const G4double innerRadius, const G4double outerRadius, const G4double radialSegmentThickness, const G4double startPhi = 0*degree, const G4double endPhi = 360*degree, const G4double phiSegmentDegrees = 360*degree, const G4double startTheta = 0*degree, const G4double endTheta = 180*degree, const G4double thetaSegmentDegrees = 180*degree);
    
    //析构函数
    ~SphericalParameterisation() override {}

    //打印指定拷贝编号的球体尺寸（用于调试验证）
    void PrintComputeDimensions(const G4int copyNo = -1); 

    //将参数化体放置到母体中，自动计算体素数量
    void Place(G4String name, G4LogicalVolume* parameterisation_logical, G4LogicalVolume* mother_logical);
    
    //重写的方法
    void ComputeDimensions(G4Sphere& sphere, const G4int copyNo, const G4VPhysicalVolume*) const override;
    void ComputeTransformation(const G4int, G4VPhysicalVolume* physVol) const override;
    G4Material* ComputeMaterial(const G4int copyNo, G4VPhysicalVolume* currentVol, const G4VTouchable* parentTouch = nullptr) override;

    //获取安全间距参数
    G4double GetRadiusSafety() const { return _radiusSafety; }
    G4double GetPhiSafety() const { return _phiSafety; }
    G4double GetThetaSafety() const { return _thetaSafety; }
    //todo:： 移除特定copynumber
    const std::vector<int>& GetSkipVoxe() const{return _skipVoxe;}
    //! 获取总copynumber
    G4int GetCopyNumber()const{return _nCopies;}


    //设置安全间距参数
    void SetRadiusSafety(G4double newVal) { _radiusSafety = newVal; }
    void SetPhiSafety(G4double newVal) { _phiSafety = newVal; }
    void SetThetaSafety(G4double newVal) { _thetaSafety = newVal; }
    //todo:： 移除特定copynumber
    void SetSkipVoxe(const std::vector<int>& newVec);
    // 设置体素材料
    void SetVacuumMaterial(G4Material* mat) { _vacuumMaterial = mat; }
      
  private:

    //验证用户输入的径向、φ、θ范围能否被对应的步长整除，确保不产生截断的体素
    void VerifyUserDimensions(); 

    //用户传入的参数（部分可选）
    G4double _innerRadius, _outerRadius, _radialSegmentThickness;
    G4double _startPhi, _endPhi, _phiSegmentDegrees;
    G4double _startTheta, _endTheta, _thetaSegmentDegrees;

    //类内部计算的属性
    G4int _radialIncrements, _phiIncrements, _thetaIncrements, _nCopies;

    //安全间距参数：相邻体素表面之间的间隙
    G4double _radiusSafety, _phiSafety, _thetaSafety;

    //todo:： 移除特定copynumber
    std::vector<int> _skipVoxe;
    //真空材料指针（用于跳过的体素）
    G4Material* _vacuumMaterial;

    //静态测试球体，避免在测试时创建大量 G4Sphere 对象
    static G4Sphere testSphere;

    //空实现：隐藏编译器警告，重写所有从基类继承的其他 ComputeDimensions 虚函数
    // 其他几何体
    void ComputeDimensions (G4Box&, const G4int, const G4VPhysicalVolume*) const override {}
    void ComputeDimensions (G4Trd&, const G4int, const G4VPhysicalVolume*) const override {}
    void ComputeDimensions (G4Tubs&, const G4int, const G4VPhysicalVolume*) const override {}
    void ComputeDimensions (G4Trap&, const G4int, const G4VPhysicalVolume*) const override {}
    void ComputeDimensions (G4Cons&, const G4int,const G4VPhysicalVolume*) const override {}
    void ComputeDimensions (G4Orb&, const G4int, const G4VPhysicalVolume*) const override {}
    void ComputeDimensions (G4Ellipsoid&, const G4int, const G4VPhysicalVolume*) const override {}
    void ComputeDimensions (G4Torus&, const G4int, const G4VPhysicalVolume*) const override {}
    void ComputeDimensions (G4Para&, const G4int, const G4VPhysicalVolume*) const override {}
    void ComputeDimensions (G4Hype&, const G4int, const G4VPhysicalVolume*) const override {}
    void ComputeDimensions (G4Polycone&, const G4int, const G4VPhysicalVolume*) const override {}
    void ComputeDimensions (G4Polyhedra&, const G4int, const G4VPhysicalVolume*) const override {}

};
