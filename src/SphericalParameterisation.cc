//Geant4 头文件
#include "G4Sphere.hh"
#include "G4ThreeVector.hh"
#include "G4PVParameterised.hh"
#include "G4VPhysicalVolume.hh"
#include "G4NistManager.hh"
#include "G4VisAttributes.hh"
#include "G4LogicalVolume.hh"
//标准库
#include <cmath>
//用户自定义头文件
#include "SphericalParameterisation.hh"

//
//定义静态对象
//

//这是一个全局对象，是 SphericalParameterisation 的静态成员
//定义为静态的原因：在测试参数化时不需要创建大量的 G4Sphere 测试对象
G4Sphere SphericalParameterisation::testSphere = G4Sphere("TestSphere", 0.*CLHEP::cm, 5.*CLHEP::cm, 0.*CLHEP::deg, 360.*CLHEP::deg, 0.*CLHEP::deg, 180.*CLHEP::deg);

//
//类成员函数定义
//

SphericalParameterisation::SphericalParameterisation(const G4double innerRadius, const G4double outerRadius, const G4double radialSegmentThickness, const G4double startPhi, const G4double endPhi, const G4double phiSegmentDegrees, const G4double startTheta, const G4double endTheta, const G4double thetaSegmentDegrees)
{
    _innerRadius = innerRadius;
    _outerRadius = outerRadius;
    _radialSegmentThickness = radialSegmentThickness;
    
    _startPhi = startPhi;
    _endPhi = endPhi;
    _phiSegmentDegrees = phiSegmentDegrees;

    _startTheta = startTheta;
    _endTheta = endTheta;
    _thetaSegmentDegrees = thetaSegmentDegrees;

    //验证用户输入的径向、φ、θ范围能否被对应的步长整除，确保不产生截断的体素
    VerifyUserDimensions(); 

    //预计算各维度的分段数量
    _radialIncrements = (_outerRadius-_innerRadius)/_radialSegmentThickness;
    _phiIncrements = (_endPhi-_startPhi)/_phiSegmentDegrees;
    _thetaIncrements = (_endTheta-_startTheta)/_thetaSegmentDegrees;
    //! [0, _nCopies-1]
    _nCopies = _thetaIncrements*_phiIncrements*_radialIncrements;

    //设置安全间距的默认值
    _radiusSafety = 1e-3*nm;
    _phiSafety = 0;
    _thetaSafety = 0;
    //默认不移除
    _skipVoxe={};
    //默认移除材料为真空
    G4NistManager* nist_manager = G4NistManager::Instance();
    _vacuumMaterial=nist_manager->FindOrBuildMaterial("G4_Galactic");

}

void SphericalParameterisation::VerifyUserDimensions()
{
    G4double radiusRange = _outerRadius - _innerRadius;
    G4double phiRange = _endPhi - _startPhi;
    G4double thetaRange = _endTheta - _startTheta;

    //fmod 存在浮点误差，即使完全整除也可能不返回0，因此使用 > 0.2 作为阈值
    if (std::fmod(radiusRange,_radialSegmentThickness) > 0.2)
    {
        G4cout << "SphericalParameterisation: 径向范围不能被请求的径向分段厚度整除。" << G4endl; abort();
    }
    if (std::fmod(phiRange,_phiSegmentDegrees) > 0.2)
    {
        G4cout << "SphericalParameterisation: φ范围不能被请求的φ分段角度整除。" << G4endl; abort();
    }
    if (std::fmod(thetaRange,_thetaSegmentDegrees) > 0.2)
    {
        G4cout << "SphericalParameterisation: θ范围不能被请求的θ分段角度整除。" << G4endl; abort();
    }
    if(_skipVoxe.empty()){
        G4cout << "SphericalParameterisation: 跳过的体素为" << G4endl; 
        for(auto val:_skipVoxe){
            G4cout<<val<<G4endl;
        }
    }else{
                G4cout << "SphericalParameterisation: 无跳过体素" << G4endl; 
    }
}

void SphericalParameterisation::ComputeDimensions(G4Sphere& sphere, const G4int copyNo, const G4VPhysicalVolume*) const
{
    //以下逻辑的说明：
    //迭代顺序为：最内层 θ → 中层 φ → 最外层 r
    //
    //θ编号何时递增？每个 copyNo 递增一次
    //θ编号何时重置为零？每 thetaIncrements 个重置一次
    //
    //φ编号何时递增？每 thetaIncrements 个 copyNo 递增一次
    //φ编号何时重置为零？每 thetaIncrements×phiIncrements 个重置一次
    //
    //r编号何时递增？每 thetaIncrements×phiIncrements 个 copyNo 递增一次
    //r编号何时重置？永不重置，因为迭代已完成




    //计算θ索引：copyNo 对 _thetaIncrements 取模
    G4int thetaNum = copyNo - (copyNo/_thetaIncrements)*_thetaIncrements;


    //计算φ索引：先除以 _thetaIncrements，再对 _phiIncrements 取模
    G4int phiNum = (copyNo/(_thetaIncrements)) - (copyNo/(_thetaIncrements*_phiIncrements))*_phiIncrements;

    //计算r索引：每遍历完一轮φ和θ后递增
    G4int radiusNum = copyNo/(_phiIncrements*_thetaIncrements);

    //设置该体素的球体参数
    sphere.SetInnerRadius((radiusNum*_radialSegmentThickness+_innerRadius)+_radiusSafety);
    sphere.SetOuterRadius(((radiusNum+1)*_radialSegmentThickness+_innerRadius));

    sphere.SetStartPhiAngle(phiNum*_phiSegmentDegrees+_startPhi);
    sphere.SetDeltaPhiAngle(_phiSegmentDegrees-_phiSafety);

    sphere.SetStartThetaAngle(thetaNum*_thetaSegmentDegrees+_startTheta);
    sphere.SetDeltaThetaAngle(_thetaSegmentDegrees-_thetaSafety);

    // G4cout << "Theta num: " << thetaNum << G4endl;
    // G4cout << "Phi num: " << phiNum << G4endl;
    // G4cout << "Radius num: " << radiusNum << G4endl;


    //拷贝编号超出范围则终止
    if(copyNo >= (_phiIncrements*_thetaIncrements*_radialIncrements)) 
    { 
        G4cout << "SphericalParameterisation 中输入了过多的拷贝编号" << G4endl; 
        abort();
    }
}

void SphericalParameterisation::ComputeTransformation(const G4int, G4VPhysicalVolume* physVol) const
{
    //相对于母体无平移和旋转
    physVol->SetTranslation(G4ThreeVector(0,0,0));
    physVol->SetRotation(0);
}

void SphericalParameterisation::Place(G4String name, G4LogicalVolume* parameterisation_logical, G4LogicalVolume* mother_logical)
{
    //使用 G4PVParameterised 将参数化体放入母体逻辑体中
    //! 调用完后并没有真正创建
    //! 360 个体素从头到尾都是通过反复修改同一个对象来"模拟"的
    new G4PVParameterised(name, parameterisation_logical, mother_logical, kUndefined, _nCopies, this, false);
}

void SphericalParameterisation::PrintComputeDimensions(const G4int copyNo)
{
    //用于验证 ComputeDimensions 算法的调试函数
    //
    //两种行为：如果指定了 copyNo，则打印该拷贝编号对应的体素尺寸
    //如果未指定（默认 -1），则遍历所有体素并打印它们的值

    //创建空指针以满足 G4VPhysicalVolume 参数要求
    G4VPhysicalVolume* dummy = nullptr;

    if (copyNo != -1) //用户指定了拷贝编号
    {
        ComputeDimensions(SphericalParameterisation::testSphere, copyNo, dummy);

        G4cout << "Dimensions for sphere copy number: " << copyNo << G4endl;

        //获取并打印球体参数
        G4cout << "Inner radius: " << testSphere.GetInnerRadius() << " mm" << G4endl;
        G4cout << "Outer radius: " << testSphere.GetOuterRadius() << " mm" << G4endl;
        G4cout << "Start phi angle: " << testSphere.GetStartPhiAngle()/deg << " degrees" << G4endl;
        G4cout << "Delta phi angle: " << testSphere.GetDeltaPhiAngle()/deg << " degrees" << G4endl;
        G4cout << "Start theta angle:  " << testSphere.GetStartThetaAngle()/deg << " degrees" << G4endl;
        G4cout << "Delta theta angle: " << testSphere.GetDeltaThetaAngle()/deg << " degrees" << G4endl;
    }
    else //未指定拷贝编号，遍历所有体素
    {
        for (int i = 0; i < _nCopies; i++)
        {
            ComputeDimensions(SphericalParameterisation::testSphere, i, dummy);

            G4cout << "Dimensions for sphere copy number: " << i << G4endl;

            //获取并打印球体参数
            G4cout << "Inner radius: " << testSphere.GetInnerRadius() << " mm" << G4endl;
            G4cout << "Outer radius: " << testSphere.GetOuterRadius() << " mm" << G4endl;
            G4cout << "Start phi angle: " << testSphere.GetStartPhiAngle()/deg << " degrees" << G4endl;
            G4cout << "Delta phi angle: " << testSphere.GetDeltaPhiAngle()/deg << " degrees" << G4endl;
            G4cout << "Start theta angle:  " << testSphere.GetStartThetaAngle()/deg << " degrees" << G4endl;
            G4cout << "Delta theta angle: " << testSphere.GetDeltaThetaAngle()/deg << " degrees" << G4endl;
            G4cout << G4endl;
        }
    }
}

G4Material* SphericalParameterisation::ComputeMaterial(const G4int copyNo, G4VPhysicalVolume* currentVol, const G4VTouchable*)
{
    G4LogicalVolume* logVol = currentVol->GetLogicalVolume();
    
    // 检查是否在跳过列表中
    if(std::find(_skipVoxe.begin(), _skipVoxe.end(), copyNo) != _skipVoxe.end())
    {
        // 设置为红色
        G4VisAttributes* redVis = new G4VisAttributes(G4Colour(1.0, 0.0, 0.0));
        redVis->SetVisibility(true);
        redVis->SetForceSolid(true);
        logVol->SetVisAttributes(redVis);
        
        // 返回真空材料
        return _vacuumMaterial;
    }
    else
    {
        // 设置为天蓝色并且透明
        G4VisAttributes* skyBlueVis = new G4VisAttributes(G4Colour(0.53, 0.81, 0.98, 0.6)); // 天蓝色，透明度0.3
        skyBlueVis->SetVisibility(true);
        skyBlueVis->SetForceSolid(true);
        logVol->SetVisAttributes(skyBlueVis);
        
        // 返回逻辑体原本的材料
        return logVol->GetMaterial();
    }
}

void SphericalParameterisation::SetSkipVoxe(const std::vector<int>& newVec)
{
    // 验证所有 copyNo 是否在有效范围内
    for(auto copyNo : newVec)
    {
        if(copyNo < 0 || copyNo >= _nCopies)
        {
            G4cout << "错误：SetSkipVoxe 中的 copyNo " << copyNo 
                   << " 超出有效范围 [0, " << _nCopies-1 << "]" << G4endl;
            abort();
        }
    }
    
    // 验证通过，设置跳过列表
   _skipVoxe=std::move(newVec);// 转移所有权避免拷贝
    
    // 打印确认信息
    if(!_skipVoxe.empty())
    {
        G4cout << "SphericalParameterisation: 已设置跳过以下体素：";
        for(auto val : _skipVoxe)
        {
            G4cout << val << " ";
        }
        G4cout << G4endl;
    }
}