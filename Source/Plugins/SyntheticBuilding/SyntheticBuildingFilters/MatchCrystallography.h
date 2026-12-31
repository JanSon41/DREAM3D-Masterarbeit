/* ============================================================================
* Copyright (c) 2009-2016 BlueQuartz Software, LLC
*
* Redistribution and use in source and binary forms, with or without modification,
* are permitted provided that the following conditions are met:
*
* Redistributions of source code must retain the above copyright notice, this
* list of conditions and the following disclaimer.
*
* Redistributions in binary form must reproduce the above copyright notice, this
* list of conditions and the following disclaimer in the documentation and/or
* other materials provided with the distribution.
*
* Neither the name of BlueQuartz Software, the US Air Force, nor the names of its
* contributors may be used to endorse or promote products derived from this software
* without specific prior written permission.
*
* THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
* AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
* IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
* DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
* FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
* DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
* SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
* CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
* OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE
* USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*
* The code contained herein was partially funded by the followig contracts:
*    United States Air Force Prime Contract FA8650-07-D-5800
*    United States Air Force Prime Contract FA8650-10-D-5210
*    United States Prime Contract Navy N00173-07-C-2068
*
* ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~ */

#pragma once

#include "OrientationLib/LaueOps/LaueOps.h"
#include "SIMPLib/Common/SIMPLibSetGetMacros.h"
#include "SIMPLib/DataArrays/NeighborList.hpp"
#include "SIMPLib/DataArrays/StatsDataArray.h"
#include "SIMPLib/Filtering/AbstractFilter.h"
#include "SIMPLib/SIMPLib.h"

#include "SyntheticBuilding/SyntheticBuildingConstants.h"
#include "SyntheticBuilding/SyntheticBuildingVersion.h"

#include "SyntheticBuilding/SyntheticBuildingDLLExport.h"

/**
 * @brief The MatchCrystallography class. See [Filter documentation](@ref matchcrystallography) for details.
 */
class SyntheticBuilding_EXPORT MatchCrystallography : public AbstractFilter
{
  Q_OBJECT
    PYB11_CREATE_BINDINGS(MatchCrystallography SUPERCLASS AbstractFilter)
    PYB11_PROPERTY(DataArrayPath InputStatsArrayPath READ getInputStatsArrayPath WRITE setInputStatsArrayPath)
    PYB11_PROPERTY(DataArrayPath CrystalStructuresArrayPath READ getCrystalStructuresArrayPath WRITE setCrystalStructuresArrayPath)
    PYB11_PROPERTY(DataArrayPath PhaseTypesArrayPath READ getPhaseTypesArrayPath WRITE setPhaseTypesArrayPath)
    PYB11_PROPERTY(DataArrayPath FeatureIdsArrayPath READ getFeatureIdsArrayPath WRITE setFeatureIdsArrayPath)
    PYB11_PROPERTY(DataArrayPath FeaturePhasesArrayPath READ getFeaturePhasesArrayPath WRITE setFeaturePhasesArrayPath)
    PYB11_PROPERTY(DataArrayPath SurfaceFeaturesArrayPath READ getSurfaceFeaturesArrayPath WRITE setSurfaceFeaturesArrayPath)
    PYB11_PROPERTY(DataArrayPath NeighborListArrayPath READ getNeighborListArrayPath WRITE setNeighborListArrayPath)
    PYB11_PROPERTY(DataArrayPath SharedSurfaceAreaListArrayPath READ getSharedSurfaceAreaListArrayPath WRITE setSharedSurfaceAreaListArrayPath)
    PYB11_PROPERTY(DataArrayPath NumFeaturesArrayPath READ getNumFeaturesArrayPath WRITE setNumFeaturesArrayPath)
    PYB11_PROPERTY(QString CellEulerAnglesArrayName READ getCellEulerAnglesArrayName WRITE setCellEulerAnglesArrayName)
    PYB11_PROPERTY(QString VolumesArrayName READ getVolumesArrayName WRITE setVolumesArrayName)
    PYB11_PROPERTY(QString FeatureEulerAnglesArrayName READ getFeatureEulerAnglesArrayName WRITE setFeatureEulerAnglesArrayName)
    PYB11_PROPERTY(QString AvgQuatsArrayName READ getAvgQuatsArrayName WRITE setAvgQuatsArrayName)
    PYB11_PROPERTY(bool IncludeSurfaceFeatures READ getIncludeSurfaceFeatures WRITE setIncludeSurfaceFeatures)
    PYB11_PROPERTY(bool EnableOrientationOptimization READ getEnableOrientationOptimization WRITE setEnableOrientationOptimization)
    PYB11_PROPERTY(bool UseFixedRandomSeeds READ getUseFixedRandomSeeds WRITE setUseFixedRandomSeeds)
    PYB11_PROPERTY(int OrientationMode READ getOrientationMode WRITE setOrientationMode)
    PYB11_PROPERTY(QString AngleFile READ getAngleFile WRITE setAngleFile)
    PYB11_PROPERTY(int InitialOrientationSeed READ getInitialOrientationSeed WRITE setInitialOrientationSeed)
    PYB11_PROPERTY(int OptimizationSeed READ getOptimizationSeed WRITE setOptimizationSeed)
    PYB11_PROPERTY(double ODFWeight READ getODFWeight WRITE setODFWeight)
    PYB11_PROPERTY(bool WriteOptimizationReport READ getWriteOptimizationReport WRITE setWriteOptimizationReport)
    PYB11_PROPERTY(QString OptimizationReportPath READ getOptimizationReportPath WRITE setOptimizationReportPath)
    PYB11_PROPERTY(int MaxIterations READ getMaxIterations WRITE setMaxIterations)
public:
  SIMPL_SHARED_POINTERS(MatchCrystallography)
  SIMPL_FILTER_NEW_MACRO(MatchCrystallography)
  SIMPL_TYPE_MACRO_SUPER_OVERRIDE(MatchCrystallography, AbstractFilter)

  ~MatchCrystallography() override;

  // Native JSON migration and read-only information for the generated GUI.
  void readFilterParameters(QJsonObject& obj) override;
  QString getAlgorithmVersion() const { return "Corrected Algorithm (Research Edition 6)"; }
  Q_PROPERTY(QString AlgorithmVersion READ getAlgorithmVersion)
  QString getMDFWeight() const { return QString::number(1.0 - getODFWeight(), 'g', 12); }
  Q_PROPERTY(QString MDFWeight READ getMDFWeight)
  enum class CubicScope { InteriorIncident, Whole };
  void configureCubicRun(CubicScope scope, uint64_t initialSeed, uint64_t optimizationSeed);

  // Input data from the StatsGenerator Data Container (or something equivalent)
  SIMPL_FILTER_PARAMETER(DataArrayPath, InputStatsArrayPath)
  Q_PROPERTY(DataArrayPath InputStatsArrayPath READ getInputStatsArrayPath WRITE setInputStatsArrayPath)

  SIMPL_FILTER_PARAMETER(DataArrayPath, CrystalStructuresArrayPath)
  Q_PROPERTY(DataArrayPath CrystalStructuresArrayPath READ getCrystalStructuresArrayPath WRITE setCrystalStructuresArrayPath)

  SIMPL_FILTER_PARAMETER(DataArrayPath, PhaseTypesArrayPath)
  Q_PROPERTY(DataArrayPath PhaseTypesArrayPath READ getPhaseTypesArrayPath WRITE setPhaseTypesArrayPath)

  // Input data from the Synthetic Data Container (or something equivalent)
  SIMPL_FILTER_PARAMETER(DataArrayPath, FeatureIdsArrayPath)
  Q_PROPERTY(DataArrayPath FeatureIdsArrayPath READ getFeatureIdsArrayPath WRITE setFeatureIdsArrayPath)

  SIMPL_FILTER_PARAMETER(DataArrayPath, FeaturePhasesArrayPath)
  Q_PROPERTY(DataArrayPath FeaturePhasesArrayPath READ getFeaturePhasesArrayPath WRITE setFeaturePhasesArrayPath)

  SIMPL_FILTER_PARAMETER(DataArrayPath, SurfaceFeaturesArrayPath)
  Q_PROPERTY(DataArrayPath SurfaceFeaturesArrayPath READ getSurfaceFeaturesArrayPath WRITE setSurfaceFeaturesArrayPath)

  SIMPL_FILTER_PARAMETER(DataArrayPath, NeighborListArrayPath)
  Q_PROPERTY(DataArrayPath NeighborListArrayPath READ getNeighborListArrayPath WRITE setNeighborListArrayPath)

  SIMPL_FILTER_PARAMETER(DataArrayPath, SharedSurfaceAreaListArrayPath)
  Q_PROPERTY(DataArrayPath SharedSurfaceAreaListArrayPath READ getSharedSurfaceAreaListArrayPath WRITE setSharedSurfaceAreaListArrayPath)

  SIMPL_FILTER_PARAMETER(DataArrayPath, NumFeaturesArrayPath)
  Q_PROPERTY(DataArrayPath NumFeaturesArrayPath READ getNumFeaturesArrayPath WRITE setNumFeaturesArrayPath)

  // Created Data Arrays
  SIMPL_FILTER_PARAMETER(QString, CellEulerAnglesArrayName)
  Q_PROPERTY(QString CellEulerAnglesArrayName READ getCellEulerAnglesArrayName WRITE setCellEulerAnglesArrayName)

  SIMPL_FILTER_PARAMETER(QString, VolumesArrayName)
  Q_PROPERTY(QString VolumesArrayName READ getVolumesArrayName WRITE setVolumesArrayName)

  SIMPL_FILTER_PARAMETER(QString, FeatureEulerAnglesArrayName)
  Q_PROPERTY(QString FeatureEulerAnglesArrayName READ getFeatureEulerAnglesArrayName WRITE setFeatureEulerAnglesArrayName)

  SIMPL_FILTER_PARAMETER(QString, AvgQuatsArrayName)
  Q_PROPERTY(QString AvgQuatsArrayName READ getAvgQuatsArrayName WRITE setAvgQuatsArrayName)

  SIMPL_FILTER_PARAMETER(bool, IncludeSurfaceFeatures)
  SIMPL_FILTER_PARAMETER(bool, EnableOrientationOptimization)
  SIMPL_FILTER_PARAMETER(bool, UseFixedRandomSeeds)
  SIMPL_FILTER_PARAMETER(int, OrientationMode)
  SIMPL_FILTER_PARAMETER(QString, AngleFile)
  SIMPL_FILTER_PARAMETER(int, InitialOrientationSeed)
  SIMPL_FILTER_PARAMETER(int, OptimizationSeed)
  SIMPL_FILTER_PARAMETER(double, ODFWeight)
  SIMPL_FILTER_PARAMETER(bool, WriteOptimizationReport)
  SIMPL_FILTER_PARAMETER(QString, OptimizationReportPath)
  SIMPL_FILTER_PARAMETER(int, MaxIterations)
  Q_PROPERTY(bool IncludeSurfaceFeatures READ getIncludeSurfaceFeatures WRITE setIncludeSurfaceFeatures)
  Q_PROPERTY(bool EnableOrientationOptimization READ getEnableOrientationOptimization WRITE setEnableOrientationOptimization)
  Q_PROPERTY(bool UseFixedRandomSeeds READ getUseFixedRandomSeeds WRITE setUseFixedRandomSeeds)
  Q_PROPERTY(int OrientationMode READ getOrientationMode WRITE setOrientationMode)
  Q_PROPERTY(QString AngleFile READ getAngleFile WRITE setAngleFile)
  Q_PROPERTY(int InitialOrientationSeed READ getInitialOrientationSeed WRITE setInitialOrientationSeed)
  Q_PROPERTY(int OptimizationSeed READ getOptimizationSeed WRITE setOptimizationSeed)
  Q_PROPERTY(double ODFWeight READ getODFWeight WRITE setODFWeight)
  Q_PROPERTY(bool WriteOptimizationReport READ getWriteOptimizationReport WRITE setWriteOptimizationReport)
  Q_PROPERTY(QString OptimizationReportPath READ getOptimizationReportPath WRITE setOptimizationReportPath)
  Q_PROPERTY(int MaxIterations READ getMaxIterations WRITE setMaxIterations)

  /**
   * @brief getCompiledLibraryName Reimplemented from @see AbstractFilter class
   */
  const QString getCompiledLibraryName() const override;

  /**
   * @brief getBrandingString Returns the branding string for the filter, which is a tag
   * used to denote the filter's association with specific plugins
   * @return Branding string
  */
  const QString getBrandingString() const override;

  /**
   * @brief getFilterVersion Returns a version string for this filter. Default
   * value is an empty string.
   * @return
   */
  const QString getFilterVersion() const override;

  /**
   * @brief newFilterInstance Reimplemented from @see AbstractFilter class
   */
  AbstractFilter::Pointer newFilterInstance(bool copyFilterParameters) const override;

  /**
   * @brief getGroupName Reimplemented from @see AbstractFilter class
   */
  const QString getGroupName() const override;

  /**
   * @brief getSubGroupName Reimplemented from @see AbstractFilter class
   */
  const QString getSubGroupName() const override;

  /**
   * @brief getUuid Return the unique identifier for this filter.
   * @return A QUuid object.
   */
  const QUuid getUuid() override;

  /**
   * @brief getHumanLabel Reimplemented from @see AbstractFilter class
   */
  const QString getHumanLabel() const override;

  /**
   * @brief setupFilterParameters Reimplemented from @see AbstractFilter class
   */
  void setupFilterParameters() override;

  /**
   * @brief readFilterParameters Reimplemented from @see AbstractFilter class
   */
  void readFilterParameters(AbstractFilterParametersReader* reader, int index) override;

  /**
   * @brief execute Reimplemented from @see AbstractFilter class
   */
  void execute() override;

  /**
  * @brief preflight Reimplemented from @see AbstractFilter class
  */
  void preflight() override;

Q_SIGNALS:
  /**
   * @brief updateFilterParameters Emitted when the Filter requests all the latest Filter parameters
   * be pushed from a user-facing control (such as a widget)
   * @param filter Filter instance pointer
   */
  void updateFilterParameters(AbstractFilter* filter);

  /**
   * @brief parametersChanged Emitted when any Filter parameter is changed internally
   */
  void parametersChanged();

  /**
   * @brief preflightAboutToExecute Emitted just before calling dataCheck()
   */
  void preflightAboutToExecute();

  /**
   * @brief preflightExecuted Emitted just after calling dataCheck()
   */
  void preflightExecuted();

protected:
  MatchCrystallography();
  /**
   * @brief dataCheck Checks for the appropriate parameter values and availability of arrays
   */
  void dataCheck();

  /**
   * @brief Initializes all the private instance variables.
   */
  void initialize();

  /**
   * @brief initializeArrays Initializes the ODF and MDF arrays for each Ensemble
   * @param ensem Ensemble index to initialize
   */
  void initializeArrays(size_t ensem);
  void matchPopulations();
private:
  bool m_Migrated = false;
  QString m_InvalidParameter;

  // Cell Data
  DEFINE_DATAARRAY_VARIABLE(int32_t, FeatureIds)
  DEFINE_DATAARRAY_VARIABLE(float, CellEulerAngles)

  // Feature Data
  DEFINE_DATAARRAY_VARIABLE(bool, SurfaceFeatures)
  DEFINE_DATAARRAY_VARIABLE(int32_t, FeaturePhases)
  DEFINE_DATAARRAY_VARIABLE(float, Volumes)
  DEFINE_DATAARRAY_VARIABLE(float, FeatureEulerAngles)
  DEFINE_DATAARRAY_VARIABLE(float, AvgQuats)
  DEFINE_DATAARRAY_VARIABLE(uint32_t, SyntheticCrystalStructures)
  NeighborList<int32_t>::WeakPointer m_NeighborList;
  NeighborList<float>::WeakPointer m_SharedSurfaceAreaList;

  // Ensemble Data
  DEFINE_DATAARRAY_VARIABLE(uint32_t, CrystalStructures)
  DEFINE_DATAARRAY_VARIABLE(PhaseType::EnumType, PhaseTypes)
  DEFINE_DATAARRAY_VARIABLE(int32_t, NumFeatures)
  StatsDataArray::WeakPointer m_StatsDataArray;

  // All other private instance variables
  float m_MdfChange;
  float m_OdfChange;

  std::vector<float> m_UnbiasedVolume;
  std::vector<float> m_TotalSurfaceArea;

  FloatArrayType::Pointer m_ActualOdf;
  FloatArrayType::Pointer m_SimOdf;
  FloatArrayType::Pointer m_ActualMdf;
  FloatArrayType::Pointer m_SimMdf;

  std::vector<std::vector<float>> m_MisorientationLists;

  QVector<LaueOps::Pointer> m_OrientationOps;

public:
  MatchCrystallography(const MatchCrystallography&) = delete; // Copy Constructor Not Implemented
  MatchCrystallography(MatchCrystallography&&) = delete;      // Move Constructor Not Implemented
  MatchCrystallography& operator=(const MatchCrystallography&) = delete; // Copy Assignment Not Implemented
  MatchCrystallography& operator=(MatchCrystallography&&) = delete;      // Move Assignment Not Implemented
};

