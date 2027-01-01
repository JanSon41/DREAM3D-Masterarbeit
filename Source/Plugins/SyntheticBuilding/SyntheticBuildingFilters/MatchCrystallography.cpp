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

#include "MatchCrystallography.h"
#include "ResearchSampling.hpp"
#include "FundamentalZone.hpp"
#include "SIMPLib/FilterParameters/ChoiceFilterParameter.h"
#include "SIMPLib/FilterParameters/InputFileFilterParameter.h"
#include "SIMPLib/FilterParameters/BooleanFilterParameter.h"
#include "SIMPLib/FilterParameters/LinkedBooleanFilterParameter.h"
#include "SIMPLib/FilterParameters/DoubleFilterParameter.h"
#include "SIMPLib/FilterParameters/OutputFileFilterParameter.h"
#include "SIMPLib/FilterParameters/PreflightUpdatedValueFilterParameter.h"

#include <QSaveFile>
#include <QFileInfo>
#include <QElapsedTimer>
#include <QJsonDocument>
#include <QJsonObject>

#include <QVariant>

#include <algorithm>

#include "SIMPLib/Common/Constants.h"
#include "SIMPLib/FilterParameters/AbstractFilterParametersReader.h"
#include "SIMPLib/FilterParameters/DataArraySelectionFilterParameter.h"
#include "SIMPLib/FilterParameters/IntFilterParameter.h"
#include "SIMPLib/FilterParameters/SeparatorFilterParameter.h"
#include "SIMPLib/FilterParameters/StringFilterParameter.h"
#include "SIMPLib/Geometry/ImageGeom.h"
#include "SIMPLib/Math/SIMPLibRandom.h"
#include "SIMPLib/StatsData/PrecipitateStatsData.h"
#include "SIMPLib/StatsData/PrimaryStatsData.h"
#include "SIMPLib/Utilities/TimeUtilities.h"

#include "OrientationLib/LaueOps/CubicOps.h"
#include "OrientationLib/LaueOps/HexagonalOps.h"
#include "OrientationLib/LaueOps/LaueOps.h"
#include "OrientationLib/LaueOps/OrthoRhombicOps.h"
#include "OrientationLib/Texture/Texture.hpp"

#include "SyntheticBuilding/SyntheticBuildingConstants.h"
#include "SyntheticBuilding/SyntheticBuildingVersion.h"

#include "EbsdLib/EbsdConstants.h"

// -----------------------------------------------------------------------------
//
// -----------------------------------------------------------------------------
MatchCrystallography::MatchCrystallography()
: m_InputStatsArrayPath(SIMPL::Defaults::StatsGenerator, SIMPL::Defaults::CellEnsembleAttributeMatrixName, SIMPL::EnsembleData::Statistics)
, m_CrystalStructuresArrayPath(SIMPL::Defaults::StatsGenerator, SIMPL::Defaults::CellEnsembleAttributeMatrixName, SIMPL::EnsembleData::CrystalStructures)
, m_PhaseTypesArrayPath(SIMPL::Defaults::StatsGenerator, SIMPL::Defaults::CellEnsembleAttributeMatrixName, SIMPL::EnsembleData::PhaseTypes)
, m_FeatureIdsArrayPath(SIMPL::Defaults::SyntheticVolumeDataContainerName, SIMPL::Defaults::CellAttributeMatrixName, SIMPL::CellData::FeatureIds)
, m_FeaturePhasesArrayPath(SIMPL::Defaults::SyntheticVolumeDataContainerName, SIMPL::Defaults::CellFeatureAttributeMatrixName, SIMPL::FeatureData::Phases)
, m_SurfaceFeaturesArrayPath(SIMPL::Defaults::SyntheticVolumeDataContainerName, SIMPL::Defaults::CellFeatureAttributeMatrixName, SIMPL::FeatureData::SurfaceFeatures)
, m_NeighborListArrayPath(SIMPL::Defaults::SyntheticVolumeDataContainerName, SIMPL::Defaults::CellFeatureAttributeMatrixName, SIMPL::FeatureData::NeighborList)
, m_SharedSurfaceAreaListArrayPath(SIMPL::Defaults::SyntheticVolumeDataContainerName, SIMPL::Defaults::CellFeatureAttributeMatrixName, SIMPL::FeatureData::SharedSurfaceAreaList)
, m_NumFeaturesArrayPath(SIMPL::Defaults::SyntheticVolumeDataContainerName, SIMPL::Defaults::CellEnsembleAttributeMatrixName, SIMPL::EnsembleData::NumFeatures)
, m_CellEulerAnglesArrayName(SIMPL::CellData::EulerAngles)
, m_VolumesArrayName(SIMPL::FeatureData::Volumes)
, m_FeatureEulerAnglesArrayName(SIMPL::FeatureData::EulerAngles)
, m_AvgQuatsArrayName(SIMPL::FeatureData::AvgQuats)
, m_IncludeSurfaceFeatures(true)
, m_EnableOrientationOptimization(true)
, m_UseFixedRandomSeeds(false)
, m_OrientationMode(0)
, m_AngleFile(QString())
, m_InitialOrientationSeed(731)
, m_OptimizationSeed(11)
, m_ODFWeight(0.5)
, m_WriteOptimizationReport(false)
, m_OptimizationReportPath(QString())
, m_MaxIterations(100000)
{
  m_NeighborList = NeighborList<int32_t>::NullPointer();
  m_SharedSurfaceAreaList = NeighborList<float>::NullPointer();
  m_StatsDataArray = StatsDataArray::NullPointer();

  m_MdfChange = m_OdfChange = 0.0f;

  m_ActualOdf = FloatArrayType::NullPointer();
  m_SimOdf = FloatArrayType::NullPointer();
  m_ActualMdf = FloatArrayType::NullPointer();
  m_SimMdf = FloatArrayType::NullPointer();

  m_OrientationOps = LaueOps::getOrientationOpsQVector();

}

// -----------------------------------------------------------------------------
//
// -----------------------------------------------------------------------------
MatchCrystallography::~MatchCrystallography() = default;

// -----------------------------------------------------------------------------
//
// -----------------------------------------------------------------------------
void MatchCrystallography::setupFilterParameters()
{
  FilterParameterVector parameters;
  auto version = SIMPL_NEW_PREFLIGHTUPDATEDVALUE_FP("Algorithm Version", AlgorithmVersion, FilterParameter::Parameter, MatchCrystallography);
  version->setReadOnly(true);
  parameters.push_back(version);
  auto mode = ChoiceFilterParameter::New();
  mode->setHumanLabel("Orientation Mode");
  mode->setPropertyName("OrientationMode");
  mode->setChoices(QVector<QString>{"StatsGenerator ODF (legacy sampling)", "Isotropic Haar (disable optimization)", "Empirical angles (disable optimization)", "Corrected ODF (Fundamental Zone)"});
  mode->setCategory(FilterParameter::Parameter);
  mode->setSetterCallback(SIMPL_BIND_SETTER(MatchCrystallography, this, OrientationMode));
  mode->setGetterCallback(SIMPL_BIND_GETTER(MatchCrystallography, this, OrientationMode));
  parameters.push_back(mode);
  parameters.push_back(SIMPL_NEW_INPUT_FILE_FP("Angle File (empirical only, unsmoothed)", AngleFile, FilterParameter::Parameter, MatchCrystallography, "*.txt"));
  parameters.push_back(SIMPL_NEW_BOOL_FP("Include Surface Features", IncludeSurfaceFeatures, FilterParameter::Parameter, MatchCrystallography));
  QStringList links;
  links << "MaxIterations";
  parameters.push_back(SIMPL_NEW_LINKED_BOOL_FP("Enable Orientation Optimization", EnableOrientationOptimization, FilterParameter::Parameter, MatchCrystallography, links));
  parameters.push_back(SIMPL_NEW_INTEGER_FP("Maximum Number of Iterations (Swaps)", MaxIterations, FilterParameter::Parameter, MatchCrystallography));

  links.clear();
  links << "InitialOrientationSeed" << "OptimizationSeed";
  parameters.push_back(SIMPL_NEW_LINKED_BOOL_FP("Use Fixed Random Seeds", UseFixedRandomSeeds, FilterParameter::Parameter, MatchCrystallography, links));
  parameters.push_back(SIMPL_NEW_INTEGER_FP("Initial Orientation Seed", InitialOrientationSeed, FilterParameter::Parameter, MatchCrystallography));
  parameters.push_back(SIMPL_NEW_INTEGER_FP("Optimization Seed", OptimizationSeed, FilterParameter::Parameter, MatchCrystallography));
  parameters.push_back(SIMPL_NEW_DOUBLE_FP("ODF Weight", ODFWeight, FilterParameter::Parameter, MatchCrystallography));
  auto weight = SIMPL_NEW_PREFLIGHTUPDATEDVALUE_FP("MDF Weight", MDFWeight, FilterParameter::Parameter, MatchCrystallography);
  weight->setReadOnly(true);
  parameters.push_back(weight);
  links.clear();
  links << "OptimizationReportPath";
  parameters.push_back(SIMPL_NEW_LINKED_BOOL_FP("Write Optimization Report", WriteOptimizationReport, FilterParameter::Parameter, MatchCrystallography, links));
  parameters.push_back(SIMPL_NEW_OUTPUT_FILE_FP("Optimization Report Path", OptimizationReportPath, FilterParameter::Parameter, MatchCrystallography, "*.json", "JSON"));
  parameters.push_back(SeparatorFilterParameter::New("Cell Data", FilterParameter::RequiredArray));
  {
    DataArraySelectionFilterParameter::RequirementType req = DataArraySelectionFilterParameter::CreateRequirement(SIMPL::TypeNames::Int32, 1, AttributeMatrix::Type::Cell, IGeometry::Type::Image);
    parameters.push_back(SIMPL_NEW_DA_SELECTION_FP("Feature Ids", FeatureIdsArrayPath, FilterParameter::RequiredArray, MatchCrystallography, req));
  }
  parameters.push_back(SeparatorFilterParameter::New("Cell Feature Data", FilterParameter::RequiredArray));
  {
    DataArraySelectionFilterParameter::RequirementType req =
        DataArraySelectionFilterParameter::CreateRequirement(SIMPL::TypeNames::Int32, 1, AttributeMatrix::Type::CellFeature, IGeometry::Type::Image);
    parameters.push_back(SIMPL_NEW_DA_SELECTION_FP("Phases", FeaturePhasesArrayPath, FilterParameter::RequiredArray, MatchCrystallography, req));
  }
  {
    DataArraySelectionFilterParameter::RequirementType req =
        DataArraySelectionFilterParameter::CreateRequirement(SIMPL::TypeNames::Bool, 1, AttributeMatrix::Type::CellFeature, IGeometry::Type::Image);
    parameters.push_back(SIMPL_NEW_DA_SELECTION_FP("Surface Features", SurfaceFeaturesArrayPath, FilterParameter::RequiredArray, MatchCrystallography, req));
  }
  {
    DataArraySelectionFilterParameter::RequirementType req =
        DataArraySelectionFilterParameter::CreateRequirement(SIMPL::TypeNames::NeighborList, 1, AttributeMatrix::Type::CellFeature, IGeometry::Type::Image);
    parameters.push_back(SIMPL_NEW_DA_SELECTION_FP("Neighbor List", NeighborListArrayPath, FilterParameter::RequiredArray, MatchCrystallography, req));
  }
  {
    DataArraySelectionFilterParameter::RequirementType req =
        DataArraySelectionFilterParameter::CreateRequirement(SIMPL::TypeNames::NeighborList, 1, AttributeMatrix::Type::CellFeature, IGeometry::Type::Image);
    parameters.push_back(SIMPL_NEW_DA_SELECTION_FP("Shared Surface Area List", SharedSurfaceAreaListArrayPath, FilterParameter::RequiredArray, MatchCrystallography, req));
  }
  parameters.push_back(SeparatorFilterParameter::New("Cell Ensemble Data", FilterParameter::RequiredArray));
  {
    DataArraySelectionFilterParameter::RequirementType req =
        DataArraySelectionFilterParameter::CreateRequirement(SIMPL::TypeNames::StatsDataArray, 1, AttributeMatrix::Type::CellEnsemble, IGeometry::Type::Any);
    IGeometry::Types geomTypes;
    geomTypes.push_back(IGeometry::Type::Image);
    geomTypes.push_back(IGeometry::Type::Unknown);
    req.dcGeometryTypes = geomTypes;
    parameters.push_back(SIMPL_NEW_DA_SELECTION_FP("Statistics", InputStatsArrayPath, FilterParameter::RequiredArray, MatchCrystallography, req));
  }
  {
    DataArraySelectionFilterParameter::RequirementType req =
        DataArraySelectionFilterParameter::CreateRequirement(SIMPL::TypeNames::UInt32, 1, AttributeMatrix::Type::CellEnsemble, IGeometry::Type::Any);
    IGeometry::Types geomTypes;
    geomTypes.push_back(IGeometry::Type::Image);
    geomTypes.push_back(IGeometry::Type::Unknown);
    req.dcGeometryTypes = geomTypes;
    parameters.push_back(SIMPL_NEW_DA_SELECTION_FP("Crystal Structures", CrystalStructuresArrayPath, FilterParameter::RequiredArray, MatchCrystallography, req));
  }
  {
    DataArraySelectionFilterParameter::RequirementType req =
        DataArraySelectionFilterParameter::CreateRequirement(SIMPL::TypeNames::UInt32, 1, AttributeMatrix::Type::CellEnsemble, IGeometry::Type::Any);
    IGeometry::Types geomTypes;
    geomTypes.push_back(IGeometry::Type::Image);
    geomTypes.push_back(IGeometry::Type::Unknown);
    req.dcGeometryTypes = geomTypes;
    parameters.push_back(SIMPL_NEW_DA_SELECTION_FP("Phase Types", PhaseTypesArrayPath, FilterParameter::RequiredArray, MatchCrystallography, req));
  }
  {
    DataArraySelectionFilterParameter::RequirementType req =
        DataArraySelectionFilterParameter::CreateRequirement(SIMPL::TypeNames::Int32, 1, AttributeMatrix::Type::CellEnsemble, IGeometry::Type::Image);
    parameters.push_back(SIMPL_NEW_DA_SELECTION_FP("Number of Features", NumFeaturesArrayPath, FilterParameter::RequiredArray, MatchCrystallography, req));
  }
  parameters.push_back(SeparatorFilterParameter::New("Cell Data", FilterParameter::CreatedArray));
  parameters.push_back(SIMPL_NEW_STRING_FP("Euler Angles", CellEulerAnglesArrayName, FilterParameter::CreatedArray, MatchCrystallography));
  parameters.push_back(SeparatorFilterParameter::New("Cell Feature Data", FilterParameter::CreatedArray));
  parameters.push_back(SIMPL_NEW_STRING_FP("Volumes", VolumesArrayName, FilterParameter::CreatedArray, MatchCrystallography));
  parameters.push_back(SIMPL_NEW_STRING_FP("Average Euler Angles", FeatureEulerAnglesArrayName, FilterParameter::CreatedArray, MatchCrystallography));
  parameters.push_back(SIMPL_NEW_STRING_FP("Average Quaternions", AvgQuatsArrayName, FilterParameter::CreatedArray, MatchCrystallography));
  setFilterParameters(parameters);
}

// -----------------------------------------------------------------------------
//
// -----------------------------------------------------------------------------
void MatchCrystallography::readFilterParameters(QJsonObject& obj)
{
  QJsonObject data = obj;
  m_InvalidParameter.clear();
  m_Migrated = !data.contains("IncludeSurfaceFeatures");
  if(m_Migrated) data.insert("IncludeSurfaceFeatures", 0);
  if(m_Migrated && !data.contains("MaxIterations")) data.insert("MaxIterations", 1);
  for(QString key : {"IncludeSurfaceFeatures", "UseFixedRandomSeeds", "EnableOrientationOptimization", "WriteOptimizationReport"})
  {
    if(!data.contains(key)) continue;
    if(data.value(key).isBool()) data.insert(key, int(data.value(key).toBool()));
    const int value = data.value(key).toInt(-1);
    if(value != 0 && value != 1) m_InvalidParameter = key;
  }
  for(QString key : {"OrientationMode", "MaxIterations", "InitialOrientationSeed", "OptimizationSeed"})
    if(data.contains(key) && data.value(key).toInt(-1) < 0) m_InvalidParameter = key;
  if(data.value("AlgorithmVersion").toString() == "Corrected Algorithm (Cu Research Edition)") data.insert("AlgorithmVersion",getAlgorithmVersion());
  if(data.contains("AlgorithmVersion") && data.value("AlgorithmVersion").toString() != getAlgorithmVersion())
    m_InvalidParameter = "AlgorithmVersion (only corrected Research Edition is available)";
  if(data.contains("ODFWeight") && !data.value("ODFWeight").isDouble()) m_InvalidParameter = "ODFWeight";
  AbstractFilter::readFilterParameters(data);
}

void MatchCrystallography::readFilterParameters(AbstractFilterParametersReader* reader, int index)
{
  reader->openFilterGroup(this, index);
  m_Migrated = reader->readValue("InitialOrientationSeed", -1) == -1;
  setIncludeSurfaceFeatures(reader->readValue("IncludeSurfaceFeatures", false));
  setEnableOrientationOptimization(reader->readValue("EnableOrientationOptimization", getEnableOrientationOptimization()));
  setUseFixedRandomSeeds(reader->readValue("UseFixedRandomSeeds", getUseFixedRandomSeeds()));
  setOrientationMode(reader->readValue("OrientationMode", 0));
  setAngleFile(reader->readString("AngleFile", QString()));
  setInitialOrientationSeed(reader->readValue("InitialOrientationSeed", getInitialOrientationSeed()));
  setOptimizationSeed(reader->readValue("OptimizationSeed", getOptimizationSeed()));
  setODFWeight(reader->readValue("ODFWeight", getODFWeight()));
  setWriteOptimizationReport(reader->readValue("WriteOptimizationReport", getWriteOptimizationReport()));
  setOptimizationReportPath(reader->readString("OptimizationReportPath", getOptimizationReportPath()));
  setMaxIterations(reader->readValue("MaxIterations", m_Migrated ? 1 : getMaxIterations()));
  setInputStatsArrayPath(reader->readDataArrayPath("InputStatsArrayPath", getInputStatsArrayPath()));
  setCrystalStructuresArrayPath(reader->readDataArrayPath("CrystalStructuresArrayPath", getCrystalStructuresArrayPath()));
  setPhaseTypesArrayPath(reader->readDataArrayPath("PhaseTypesArrayPath", getPhaseTypesArrayPath()));
  setFeatureIdsArrayPath(reader->readDataArrayPath("FeatureIdsArrayPath", getFeatureIdsArrayPath()));
  setFeaturePhasesArrayPath(reader->readDataArrayPath("FeaturePhasesArrayPath", getFeaturePhasesArrayPath()));
  setSurfaceFeaturesArrayPath(reader->readDataArrayPath("SurfaceFeaturesArrayPath", getSurfaceFeaturesArrayPath()));
  setNeighborListArrayPath(reader->readDataArrayPath("NeighborListArrayPath", getNeighborListArrayPath()));
  setNumFeaturesArrayPath(reader->readDataArrayPath("NumFeaturesArrayPath", getNumFeaturesArrayPath()));
  setSharedSurfaceAreaListArrayPath(reader->readDataArrayPath("SharedSurfaceAreaListArrayPath", getSharedSurfaceAreaListArrayPath()));
  setCellEulerAnglesArrayName(reader->readString("CellEulerAnglesArrayName", getCellEulerAnglesArrayName()));
  setVolumesArrayName(reader->readString("VolumesArrayName", getVolumesArrayName()));
  setFeatureEulerAnglesArrayName(reader->readString("FeatureEulerAnglesArrayName", getFeatureEulerAnglesArrayName()));
  setAvgQuatsArrayName(reader->readString("AvgQuatsArrayName", getAvgQuatsArrayName()));
  reader->closeFilterGroup();
}

// -----------------------------------------------------------------------------
//
// -----------------------------------------------------------------------------
void MatchCrystallography::initialize()
{
  m_NeighborList = NeighborList<int32_t>::NullPointer();
  m_SharedSurfaceAreaList = NeighborList<float>::NullPointer();
  m_StatsDataArray = StatsDataArray::NullPointer();

  m_MdfChange = m_OdfChange = 0.0f;
  m_UnbiasedVolume.clear();
  m_TotalSurfaceArea.clear();

  m_ActualOdf = FloatArrayType::NullPointer();
  m_SimOdf = FloatArrayType::NullPointer();
  m_ActualMdf = FloatArrayType::NullPointer();
  m_SimMdf = FloatArrayType::NullPointer();
  m_MisorientationLists.clear();

  m_OrientationOps = LaueOps::getOrientationOpsQVector();
}

// -----------------------------------------------------------------------------
//
// -----------------------------------------------------------------------------
void MatchCrystallography::dataCheck()
{
  setErrorCondition(0);
  setWarningCondition(0);
  initialize();
  if(m_Migrated)
  {
    setWarningCondition(55010);
    notifyWarningMessage(getHumanLabel(), "Legacy pipeline migrated to corrected Cubic High, interior only. Review settings before saving.", 55010);
  }
  QString problem;
  if(m_OrientationMode<0 || m_OrientationMode>3) problem = "Invalid orientation mode";
  else if(m_OrientationMode && m_EnableOrientationOptimization) problem = "Disable optimization for Haar, empirical or corrected FZ sampling. FZ requires a flat Cubic High ODF.";
  if(m_OrientationMode==2 && !QFileInfo(m_AngleFile).isReadable()) problem = "Select a readable ODF angle file";
  if(!m_InvalidParameter.isEmpty()) problem = "Invalid pipeline parameter: " + m_InvalidParameter;
  if(!(m_ODFWeight >= 0 && m_ODFWeight <= 1)) problem = "ODF Weight must be in [0,1]";
  if(m_InitialOrientationSeed < 0 || m_OptimizationSeed < 0 || m_MaxIterations < 0)
    problem = "Seeds and Max Iterations must be integers in [0,2147483647]";
  if(m_WriteOptimizationReport)
  {
    QFileInfo file(m_OptimizationReportPath);
    if(file.suffix().toLower() != "json" || !QFileInfo(file.absolutePath()).isWritable() ||
       (file.exists() && (!file.isFile() || !file.isWritable())))
      problem = "Choose a writable .json report in an existing directory";
  }
  if(!problem.isEmpty())
  {
    setErrorCondition(-55010);
    notifyErrorMessage(getHumanLabel(), problem, getErrorCondition());
    return;
  }
  DataArrayPath tempPath;

  getDataContainerArray()->getPrereqGeometryFromDataContainer<ImageGeom, AbstractFilter>(this, getFeatureIdsArrayPath().getDataContainerName());

  QVector<size_t> cDims(1, 1);
  // Cell Data
  m_FeatureIdsPtr = getDataContainerArray()->getPrereqArrayFromPath<DataArray<int32_t>, AbstractFilter>(this, getFeatureIdsArrayPath(),
                                                                                                        cDims); /* Assigns the shared_ptr<> to an instance variable that is a weak_ptr<> */
  if(nullptr != m_FeatureIdsPtr.lock())                                                                         /* Validate the Weak Pointer wraps a non-nullptr pointer to a DataArray<T> object */
  {
    m_FeatureIds = m_FeatureIdsPtr.lock()->getPointer(0);
  } /* Now assign the raw pointer to data from the DataArray<T> object */

  cDims[0] = 3;
  tempPath.update(getFeatureIdsArrayPath().getDataContainerName(), getFeatureIdsArrayPath().getAttributeMatrixName(), getCellEulerAnglesArrayName());
  m_CellEulerAnglesPtr = getDataContainerArray()->createNonPrereqArrayFromPath<FloatArrayType, AbstractFilter>(this, tempPath, 0, cDims);
  if(nullptr != m_CellEulerAnglesPtr.lock()) /* Validate the Weak Pointer wraps a non-nullptr pointer to a DataArray<T> object */
  {
    m_CellEulerAngles = m_CellEulerAnglesPtr.lock()->getPointer(0);
  } /* Now assign the raw pointer to data from the DataArray<T> object */

  // Feature Data
  cDims[0] = 1;
  m_FeaturePhasesPtr = getDataContainerArray()->getPrereqArrayFromPath<DataArray<int32_t>, AbstractFilter>(this, getFeaturePhasesArrayPath(),
                                                                                                           cDims); /* Assigns the shared_ptr<> to an instance variable that is a weak_ptr<> */
  if(nullptr != m_FeaturePhasesPtr.lock())                                                                         /* Validate the Weak Pointer wraps a non-nullptr pointer to a DataArray<T> object */
  {
    m_FeaturePhases = m_FeaturePhasesPtr.lock()->getPointer(0);
  } /* Now assign the raw pointer to data from the DataArray<T> object */

  m_SurfaceFeaturesPtr = getDataContainerArray()->getPrereqArrayFromPath<DataArray<bool>, AbstractFilter>(this, getSurfaceFeaturesArrayPath(),
                                                                                                          cDims); /* Assigns the shared_ptr<> to an instance variable that is a weak_ptr<> */
  if(nullptr != m_SurfaceFeaturesPtr.lock())                                                                      /* Validate the Weak Pointer wraps a non-nullptr pointer to a DataArray<T> object */
  {
    m_SurfaceFeatures = m_SurfaceFeaturesPtr.lock()->getPointer(0);
  } /* Now assign the raw pointer to data from the DataArray<T> object */

  tempPath.update(getFeaturePhasesArrayPath().getDataContainerName(), getFeaturePhasesArrayPath().getAttributeMatrixName(), getVolumesArrayName());
  m_VolumesPtr = getDataContainerArray()->createNonPrereqArrayFromPath<DataArray<float>, AbstractFilter, float>(this, tempPath, 0,
                                                                                                                cDims); /* Assigns the shared_ptr<> to an instance variable that is a weak_ptr<> */
  if(nullptr != m_VolumesPtr.lock()) /* Validate the Weak Pointer wraps a non-nullptr pointer to a DataArray<T> object */
  {
    m_Volumes = m_VolumesPtr.lock()->getPointer(0);
  } /* Now assign the raw pointer to data from the DataArray<T> object */

  cDims[0] = 3;
  tempPath.update(getFeaturePhasesArrayPath().getDataContainerName(), getFeaturePhasesArrayPath().getAttributeMatrixName(), getFeatureEulerAnglesArrayName());
  m_FeatureEulerAnglesPtr = getDataContainerArray()->createNonPrereqArrayFromPath<DataArray<float>, AbstractFilter, float>(
      this, tempPath, 0, cDims);                      /* Assigns the shared_ptr<> to an instance variable that is a weak_ptr<> */
  if(nullptr != m_FeatureEulerAnglesPtr.lock())       /* Validate the Weak Pointer wraps a non-nullptr pointer to a DataArray<T> object */
  {
    m_FeatureEulerAngles = m_FeatureEulerAnglesPtr.lock()->getPointer(0);
  } /* Now assign the raw pointer to data from the DataArray<T> object */

  cDims[0] = 4;
  tempPath.update(getFeaturePhasesArrayPath().getDataContainerName(), getFeaturePhasesArrayPath().getAttributeMatrixName(), getAvgQuatsArrayName());
  m_AvgQuatsPtr = getDataContainerArray()->createNonPrereqArrayFromPath<DataArray<float>, AbstractFilter, float>(this, tempPath, 0,
                                                                                                                 cDims); /* Assigns the shared_ptr<> to an instance variable that is a weak_ptr<> */
  if(nullptr != m_AvgQuatsPtr.lock()) /* Validate the Weak Pointer wraps a non-nullptr pointer to a DataArray<T> object */
  {
    m_AvgQuats = m_AvgQuatsPtr.lock()->getPointer(0);
  } /* Now assign the raw pointer to data from the DataArray<T> object */

  cDims[0] = 1;
  // Now we are going to get a "Pointer" to the NeighborList object out of the DataContainer
  m_NeighborList = getDataContainerArray()->getPrereqArrayFromPath<NeighborList<int>, AbstractFilter>(this, getNeighborListArrayPath(), cDims);
  m_SharedSurfaceAreaList = getDataContainerArray()->getPrereqArrayFromPath<NeighborList<float>, AbstractFilter>(this, getSharedSurfaceAreaListArrayPath(), cDims);

  // Ensemble Data
  m_NumFeaturesPtr = getDataContainerArray()->getPrereqArrayFromPath<DataArray<int32_t>, AbstractFilter>(this, getNumFeaturesArrayPath(),
                                                                                                         cDims); /* Assigns the shared_ptr<> to an instance variable that is a weak_ptr<> */
  if(nullptr != m_NumFeaturesPtr.lock())                                                                         /* Validate the Weak Pointer wraps a non-nullptr pointer to a DataArray<T> object */
  {
    m_NumFeatures = m_NumFeaturesPtr.lock()->getPointer(0);
  } /* Now assign the raw pointer to data from the DataArray<T> object */

  m_StatsDataArray = getDataContainerArray()->getPrereqArrayFromPath<StatsDataArray, AbstractFilter>(this, getInputStatsArrayPath(), cDims);
  if(m_StatsDataArray.lock() == nullptr)
  {
    QString ss = QObject::tr("Statistics array is not initialized correctly. The path is %1").arg(getInputStatsArrayPath().serialize());
    setErrorCondition(-308);
    notifyErrorMessage(getHumanLabel(), ss, -308);
  }

  m_CrystalStructuresPtr = getDataContainerArray()->getPrereqArrayFromPath<DataArray<unsigned int>, AbstractFilter>(this, getCrystalStructuresArrayPath(), cDims);
  if(nullptr != m_CrystalStructuresPtr.lock()) /* Validate the Weak Pointer wraps a non-nullptr pointer to a DataArray<T> object */
  {
    m_CrystalStructures = m_CrystalStructuresPtr.lock()->getPointer(0);
  }

  m_PhaseTypesPtr = getDataContainerArray()->getPrereqArrayFromPath<DataArray<unsigned int>, AbstractFilter>(this, getPhaseTypesArrayPath(),
                                                                                                             cDims); /* Assigns the shared_ptr<> to an instance variable that is a weak_ptr<> */
  if(nullptr != m_PhaseTypesPtr.lock()) /* Validate the Weak Pointer wraps a non-nullptr pointer to a DataArray<T> object */
  {
    m_PhaseTypes = m_PhaseTypesPtr.lock()->getPointer(0);
  } /* Now assign the raw pointer to data from the DataArray<T> object */

  // Now create the output CrystalStructures Array
  tempPath.update(getNumFeaturesArrayPath().getDataContainerName(), getNumFeaturesArrayPath().getAttributeMatrixName(), "CrystalStructures");
  m_SyntheticCrystalStructuresPtr = getDataContainerArray()->createNonPrereqArrayFromPath<UInt32ArrayType, AbstractFilter>(
      this, tempPath, true, cDims);                           /* Assigns the shared_ptr<>(this, tempPath, true, dims); Assigns the shared_ptr<> to an instance variable that is a weak_ptr<> */
  if(nullptr != m_SyntheticCrystalStructuresPtr.lock())       /* Validate the Weak Pointer wraps a non-nullptr pointer to a DataArray<T> object */
  {
    m_SyntheticCrystalStructures = m_SyntheticCrystalStructuresPtr.lock()->getPointer(0);
  } /* Now assign the raw pointer to data from the DataArray<T> object */
  if(getErrorCondition() < 0) return;
  try
  {
    const size_t n = m_PhaseTypesPtr.lock()->getNumberOfTuples();
    if(n < 2 || m_CrystalStructuresPtr.lock()->getNumberOfTuples() != n)
      throw std::invalid_argument("Inconsistent phase and symmetry arrays");
    if(n>2 && m_OrientationMode==2) throw std::invalid_argument("Empirical file requires one population");
    if(getInPreflight() && (!m_CrystalStructuresPtr.lock()->isAllocated() || !m_PhaseTypesPtr.lock()->isAllocated())) return;
    for(size_t i=1;i<n;++i)
      if(m_CrystalStructures[i] != Ebsd::CrystalStructure::Cubic_High ||
         (m_PhaseTypes[i] != static_cast<PhaseType::EnumType>(PhaseType::Type::Primary) &&
          !(n==2 && m_PhaseTypes[i] == static_cast<PhaseType::EnumType>(PhaseType::Type::Precipitate))))
        throw std::invalid_argument("Match requires Cubic High primary populations or one Cubic High precipitate. Insert transformations afterwards.");
    if(getInPreflight() && m_FeatureIdsPtr.lock()->isAllocated() && m_FeaturePhasesPtr.lock()->isAllocated() &&
       m_SurfaceFeaturesPtr.lock()->isAllocated()) matchPopulations();
  }
  catch(const std::exception& e)
  {
    setErrorCondition(-55011);
    notifyErrorMessage(getHumanLabel(), QString::fromUtf8(e.what()), getErrorCondition());
  }
}

// -----------------------------------------------------------------------------
//
// -----------------------------------------------------------------------------
void MatchCrystallography::preflight()
{
  setInPreflight(true);
  Q_EMIT preflightAboutToExecute();
  Q_EMIT updateFilterParameters(this);
  dataCheck();
  if(getErrorCondition() >= 0 && m_EnableOrientationOptimization && m_MaxIterations < 10)
  {
    setWarningCondition(55012);
    notifyWarningMessage(getHumanLabel(), tr("Max Iterations is %1. Below 10, the stopping rule allows no optimization proposals. "
                                             "Only initial orientations will be generated. Set at least 10 iterations or disable optimization.").arg(m_MaxIterations), 55012);
  }
  Q_EMIT preflightExecuted();
  setInPreflight(false);
}

// -----------------------------------------------------------------------------
//
// -----------------------------------------------------------------------------
void MatchCrystallography::execute()
{
  setErrorCondition(0);
  setWarningCondition(0);
  dataCheck();
  if(getErrorCondition() < 0)
  {
    return;
  }

  try
  {
    matchPopulations();
  }
  catch(const std::exception& e)
  {
    setErrorCondition(-55001);
    notifyErrorMessage(getHumanLabel(), QString::fromUtf8(e.what()), getErrorCondition());
  }
}

void MatchCrystallography::initializeArrays(size_t ensem)
{
  StatsDataArray& statsDataArray = *(m_StatsDataArray.lock());

  if(m_PhaseTypes[ensem] == static_cast<PhaseType::EnumType>(PhaseType::Type::Precipitate))
  {
    PrecipitateStatsData::Pointer pp = std::dynamic_pointer_cast<PrecipitateStatsData>(statsDataArray[ensem]);
    if(nullptr == pp)
    {
      QString ss = QObject::tr("Tried to cast a statsDataArray[%1].get() to a PrecipitateStatsData* "
                               "pointer but this resulted in a nullptr pointer. The value at m_PhaseTypes[%2] = %3 does not match up "
                               "with the type of pointer stored in the StatsDataArray (PrecipitateStatsData)\n")
                       .arg(ensem)
                       .arg(ensem)
                       .arg(static_cast<PhaseType::EnumType>(m_PhaseTypes[ensem]));
      setErrorCondition(-666);
      notifyErrorMessage(getHumanLabel(), ss, getErrorCondition());
      return;
    }
    m_ActualOdf = pp->getODF();
    m_ActualMdf = pp->getMisorientationBins();
  }
  else if(m_PhaseTypes[ensem] == static_cast<PhaseType::EnumType>(PhaseType::Type::Primary))
  {
    PrimaryStatsData::Pointer pp = std::dynamic_pointer_cast<PrimaryStatsData>(statsDataArray[ensem]);
    if(nullptr == pp)
    {
      QString ss = QObject::tr("Tried to cast a statsDataArray[%1].get() to a PrimaryStatsData* "
                               "pointer but this resulted in a nullptr pointer. The value at m_PhaseTypes[%2] = %3 does not match up "
                               "with the type of pointer stored in the StatsDataArray (PrimaryStatsData)\n")
                       .arg(ensem)
                       .arg(ensem)
                       .arg(static_cast<PhaseType::EnumType>(m_PhaseTypes[ensem]));
      setErrorCondition(-666);
      notifyErrorMessage(getHumanLabel(), ss, getErrorCondition());
      return;
    }
    m_ActualOdf = pp->getODF();
    m_ActualMdf = pp->getMisorientationBins();
  }
  else
  {
    setErrorCondition(-55000);
    QString ss;
    ss = QObject::tr("Improper phase type (%1) for matching crystallography").arg(static_cast<PhaseType::EnumType>(m_PhaseTypes[ensem]));
    notifyErrorMessage(getHumanLabel(), ss, getErrorCondition());
    return;
  }

  if(!m_ActualOdf || !m_ActualMdf || !m_ActualOdf->isAllocated() || !m_ActualMdf->isAllocated() ||
     m_ActualOdf->getSize() != CubicMatch::bins || m_ActualMdf->getSize() != CubicMatch::bins)
  {
    setErrorCondition(-55002);
    notifyErrorMessage(getHumanLabel(), QObject::tr("Expected two allocated cubic target distributions with 5832 bins"), getErrorCondition());
    return;
  }
  m_SimOdf = FloatArrayType::CreateArray(m_ActualOdf->getSize(), SIMPL::StringConstants::ODF);
  m_SimMdf = FloatArrayType::CreateArray(m_ActualMdf->getSize(), SIMPL::StringConstants::MisorientationBins);
  for(size_t j = 0; j < m_SimOdf->getSize(); j++)
  {
    m_SimOdf->setValue(j, 0.0);
  }
  for(size_t j = 0; j < m_SimMdf->getSize(); j++)
  {
    m_SimMdf->setValue(j, 0.0);
  }
}

// -----------------------------------------------------------------------------
//
// -----------------------------------------------------------------------------
AbstractFilter::Pointer MatchCrystallography::newFilterInstance(bool copyFilterParameters) const
{
  MatchCrystallography::Pointer filter = MatchCrystallography::New();
  if(copyFilterParameters)
  {
    copyFilterParameterInstanceVariables(filter.get());
    filter->m_Migrated = m_Migrated;
    filter->m_InvalidParameter = m_InvalidParameter;
  }
  return filter;
}

// -----------------------------------------------------------------------------
//
// -----------------------------------------------------------------------------
const QString MatchCrystallography::getCompiledLibraryName() const
{
  return SyntheticBuildingConstants::SyntheticBuildingBaseName;
}

// -----------------------------------------------------------------------------
//
// -----------------------------------------------------------------------------
const QString MatchCrystallography::getBrandingString() const
{
  return "SyntheticBuilding";
}

// -----------------------------------------------------------------------------
//
// -----------------------------------------------------------------------------
const QString MatchCrystallography::getFilterVersion() const
{
  QString version;
  QTextStream vStream(&version);
  vStream << SyntheticBuilding::Version::Major() << "." << SyntheticBuilding::Version::Minor() << "." << SyntheticBuilding::Version::Patch();
  return version;
}
// -----------------------------------------------------------------------------
//
// -----------------------------------------------------------------------------
const QString MatchCrystallography::getGroupName() const
{
  return SIMPL::FilterGroups::SyntheticBuildingFilters;
}

// -----------------------------------------------------------------------------
//
// -----------------------------------------------------------------------------
const QUuid MatchCrystallography::getUuid()
{
  return QUuid("{7bfb6e4a-6075-56da-8006-b262d99dff30}");
}

// -----------------------------------------------------------------------------
//
// -----------------------------------------------------------------------------
const QString MatchCrystallography::getSubGroupName() const
{
  return SIMPL::FilterSubGroups::CrystallographyFilters;
}

// -----------------------------------------------------------------------------
//
// -----------------------------------------------------------------------------
const QString MatchCrystallography::getHumanLabel() const
{
  return "Match Crystallography";
}

void MatchCrystallography::configureCubicRun(CubicScope scope, uint64_t initialSeed, uint64_t optimizationSeed)
{
  if(initialSeed > 2147483647 || optimizationSeed > 2147483647) throw std::invalid_argument("Seeds exceed signed 32-bit range");
  setIncludeSurfaceFeatures(scope == CubicScope::Whole);
  setUseFixedRandomSeeds(true);
  setInitialOrientationSeed(int(initialSeed));
  setOptimizationSeed(int(optimizationSeed));
}

void MatchCrystallography::matchPopulations()
{
  using namespace CubicMatch;
  const size_t phases = m_PhaseTypesPtr.lock()->getNumberOfTuples();
  if(m_StatsDataArray.lock()->getNumberOfTuples() != phases || m_NumFeaturesPtr.lock()->getNumberOfTuples() != phases)
    throw std::invalid_argument("Inconsistent cubic ensemble arrays");
  Empirical empirical;
  if(m_OrientationMode==2) empirical.load(m_AngleFile);
  auto distribution = [](FloatArrayType::Pointer a) {
    return Distribution(Histogram(a->getPointer(0), a->getPointer(0) + bins));
  };
  const size_t count = m_FeaturePhasesPtr.lock()->getNumberOfTuples();
  const size_t cells = m_FeatureIdsPtr.lock()->getNumberOfTuples();
  auto neighbors = m_NeighborList.lock();
  auto areas = m_SharedSurfaceAreaList.lock();
  if(count < 2 || count > size_t(std::numeric_limits<int>::max()) || m_SurfaceFeaturesPtr.lock()->getNumberOfTuples() != count ||
     neighbors->getNumberOfTuples() != count || areas->getNumberOfTuples() != count)
  {
    throw std::invalid_argument("Inconsistent cubic feature arrays");
  }
  std::vector<Grain> global(count);
  for(size_t k = 0; k < cells; ++k)
  {
    const size_t i = m_FeatureIds[k];
    if(i >= count) throw std::invalid_argument("Invalid voxel feature ID");
    ++global[i].volume; // voxel counts; common cell volume cancels in the ODF
  }
  float dx, dy, dz;
  auto dc = getDataContainerArray()->getDataContainer(m_FeatureIdsArrayPath.getDataContainerName());
  if(dc->getGeometryAs<ImageGeom>()->getNumberOfElements() != cells)
    throw std::invalid_argument("FeatureIds count differs from image geometry");
  std::tie(dx, dy, dz) = dc->getGeometryAs<ImageGeom>()->getResolution();
  const double cellVolume = double(dx) * dy * dz;
  if(!(dx > 0 && dy > 0 && dz > 0 && std::isfinite(cellVolume)))
    throw std::invalid_argument("Invalid voxel resolution");

  std::map<std::pair<int,int>,double> directed;
  auto ops = m_OrientationOps[m_CrystalStructures[1]];
  const Scope policy = m_IncludeSurfaceFeatures ? Scope::Whole : Scope::InteriorIncident;
  const bool checking = getInPreflight();
  QElapsedTimer timer;
  timer.start();
  int initial = m_InitialOrientationSeed;
  int optimization = m_OptimizationSeed;
  if(!checking && !m_UseFixedRandomSeeds)
  {
    std::random_device random;
    std::uniform_int_distribution<int> seed(0, 2147483647);
    initial = seed(random);
    optimization = seed(random);
    if(initial == optimization) optimization ^= 1;
  }
  if(!checking)
    notifyStatusMessage(getMessagePrefix(), getHumanLabel(), QString("Research Edition: initial seed %1, optimization seed %2").arg(initial).arg(optimization));
  if(neighbors->getNumberOfLists() != int(count) || areas->getNumberOfLists() != int(count))
    throw std::invalid_argument("Incomplete neighbor list storage");
  {

    for(size_t i = 1; i < count; ++i)
    {
      if(getCancel()) return;
      if(!neighbors->getList(int(i)) || !areas->getList(int(i))) throw std::invalid_argument("Missing neighbor list");
      const auto& list = (*neighbors)[i];
      const auto& surface = (*areas)[i];
      if(m_FeaturePhases[i] < 1 || size_t(m_FeaturePhases[i]) >= phases || list.size() != surface.size())
        throw std::invalid_argument("Unexpected phase or inconsistent neighbor list");
      for(size_t j = 0; j < list.size(); ++j)
      {
        if(!directed.emplace(std::make_pair(int(i), list[j]), surface[j]).second)
          throw std::invalid_argument("Duplicate directed boundary");
      }
      global[i].surface = m_SurfaceFeatures[i];
      if(global[i].volume * cellVolume > std::numeric_limits<float>::max()) throw std::invalid_argument("Feature volume exceeds float range");
    }
  }
  size_t mixed = 0;
  double mixedArea = 0;
  std::vector<std::vector<int>> ids(phases, std::vector<int>{0});
  std::vector<int> local(count);
  for(size_t i=1;i<count;++i)
  {
    auto& indices = ids[m_FeaturePhases[i]];
    local[i] = int(indices.size());
    indices.push_back(int(i));
  }
  std::vector<std::map<std::pair<int,int>,double>> contacts(phases);
  for(const auto& face : directed)
  {
    int i=face.first.first, j=face.first.second;
    auto reverse=directed.find({j,i});
    if(j<=0 || size_t(j)>=count || j==i || !global[i].volume || !global[j].volume ||
       reverse==directed.end() || reverse->second!=face.second || !(face.second>0 && std::isfinite(face.second)))
      throw std::invalid_argument("Invalid reciprocal boundary or inactive endpoint");
    if(m_FeaturePhases[i]==m_FeaturePhases[j])
      contacts[m_FeaturePhases[i]][{local[i],local[j]}]=face.second;
    else if(i<j) { ++mixed; mixedArea+=face.second; }
  }

  QJsonObject reports;
  for(size_t phase=1;phase<phases;++phase)
  {
    initializeArrays(phase);
    if(getErrorCondition()<0) return;
    const Distribution stored = distribution(m_ActualOdf);
    if(m_OrientationMode==3 && !std::all_of(stored.target.begin(),stored.target.end(),
        [&](double v){return v==stored.target.front();}))
      throw std::invalid_argument("Corrected ODF requires a constant Cubic High ODF in every population. Use mode 0 for textures or 2 for empirical angles.");
    const Distribution& odf = m_OrientationMode==3 ? FZ::flat() : stored;
    FZ::Counter counter;
    const Distribution mdf = distribution(m_ActualMdf);
    auto& boundaries = contacts[phase];
    const auto& indices = ids[phase];
    std::vector<Grain> grains(indices.size());
    const uint64_t offset = (phase-1)*UINT64_C(0x9e3779b97f4a7c15);
    Stream init(initial+offset);
    for(size_t i=1;i<indices.size();++i)
    {
      grains[i] = global[indices[i]];
      if(!checking && grains[i].volume>0)
        grains[i].e = m_OrientationMode==3 ? FZ::draw(init,counter) : m_OrientationMode==1 ? haar(init) : m_OrientationMode==2 ? empirical.draw(init) : sample(*ops, odf, init);
    }
    const bool requireArea = m_EnableOrientationOptimization && m_MaxIterations>=10 && m_ODFWeight<1;
    State state(std::move(grains), boundaries, policy, requireArea);
    if(checking) continue;
    QJsonObject report;
    auto statistics = [&](const State& s) {
      double eo = 0, em = 0, sumO = 0, sumM = 0;
      for(int b = 0; b < bins; ++b)
      {
        const double o = s.o[b] / s.volume, m = s.area ? s.m[b] / s.area : 0;
        sumO += o;
        sumM += m;
        eo += (o - odf.target[b]) * (o - odf.target[b]);
        if(s.area) em += (m - mdf.target[b]) * (m - mdf.target[b]);
      }
      return QJsonObject{{"ODF", eo}, {"MDF", s.area ? QJsonValue(em) : QJsonValue(QJsonValue::Null)}, {"J", s.area || m_ODFWeight==1 ? QJsonValue(m_ODFWeight * eo + (1 - m_ODFWeight) * em) : QJsonValue(QJsonValue::Null)},
                         {"sumODF", sumO}, {"sumMDF", sumM}, {"contacts", int(s.edges.size())}, {"area", s.area}};
    };
    auto snapshot = [&]() {
      const auto selected = statistics(state);
      return QJsonObject{{"selected", selected}, {"whole", m_IncludeSurfaceFeatures ? selected :
                          statistics(State(state.grains, boundaries, Scope::Whole, requireArea))}};
    };
    if(m_WriteOptimizationReport) report["initial"] = snapshot();
    int attempts = 0, swaps = 0, replacements = 0;
    if(m_EnableOrientationOptimization)
      optimize(state, *ops, odf, mdf, optimization+offset, m_MaxIterations, [&](){ return getCancel(); },
               [&](int step, int, int second, Euler, const Trial& trial) {
                 attempts = step;
                 if(trial.improves()) ++(second ? swaps : replacements);
               }, m_ODFWeight);
    if(getCancel()) return;

    for(size_t i=1;i<indices.size();++i) global[indices[i]].e=state.grains[i].e;
    for(int b = 0; b < bins; ++b)
    {
      m_SimOdf->setValue(b, static_cast<float>(state.o[b] / state.volume));
      m_SimMdf->setValue(b, static_cast<float>(state.area ? state.m[b] / state.area : 0));
    }
    if(m_WriteOptimizationReport)
    {
      int active = 0, surface = 0;
      double total = 0, outer = 0;
      for(size_t i = 1; i < indices.size(); ++i)
      {
        const Grain& g = state.grains[i];
        if(g.volume <= 0) continue;
        ++active;
        total += g.volume;
        if(g.surface) { ++surface; outer += g.volume; }
      }
      report["edition"] = "DREAM.3D Legacy 6.5.171 - Research Edition";
      report["algorithm"] = getAlgorithmVersion();
      report["utc"] = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
      report["initialSeed"] = initial;
      report["optimizationSeed"] = optimization;
      report["fixed"] = m_UseFixedRandomSeeds;
      report["scope"] = m_IncludeSurfaceFeatures ? "B" : "A";
      report["ODFWeight"] = m_ODFWeight;
      report["MDFWeight"] = 1 - m_ODFWeight;
      report["active"] = active;
      report["surface"] = surface;
      report["interior"] = active - surface;
      report["surfaceFraction"] = outer / total;
      report["interiorFraction"] = (total - outer) / total;
      report["maxIterations"] = m_MaxIterations;
      report["attempts"] = attempts;
      report["acceptedSwaps"] = swaps;
      report["acceptedReplacements"] = replacements;
      report["stop"] = !m_EnableOrientationOptimization ? "disabled" : attempts == m_MaxIterations ? "limit" : "rejection threshold";
      report["final"] = snapshot();
      report["seconds"] = timer.nsecsElapsed() * 1.e-9;
      report["phase"] = int(phase);
      report["mode"] = m_OrientationMode;
      if(m_OrientationMode==3)
      {
        int valid=0,partial=0;
        for(int i=0;i<bins;++i)
        {
          double v=FZ::fraction(i);
          valid+=v>0;
          partial+=v>0 && v<1;
        }
        report["method"]="Cubic FZ volume 1024 + conditional redraw + uniform cubic lift";
        report["validBins"]=valid;
        report["partialBins"]=partial;
        report["emptyBins"]=bins-valid;
        report["rejectedDraws"]=double(counter.rejected);
        report["acceptedDraws"]=double(counter.accepted);
        report["acceptanceRate"]=double(counter.accepted)/double(counter.accepted+counter.rejected);
        report["MDFSource"]="Input histogram, diagnostic only";
      }
      report["streamOffset"] = QString::number(qulonglong(offset));
      reports.insert(QString::number(int(phase)), report);
    }
  }
  if(checking || getCancel()) return;
  if(m_WriteOptimizationReport)
  {
    QJsonObject report = phases==2 ? reports.value("1").toObject() : QJsonObject{{"populations",reports}};
    report["mixedContactsExcludedFromMDF"] = int(mixed);
    report["mixedArea"] = mixedArea;
    QSaveFile file(m_OptimizationReportPath);
    const auto json = QJsonDocument(report).toJson();
    if(!file.open(QIODevice::WriteOnly) || file.write(json) != json.size() || !file.commit())
      throw std::runtime_error("Cannot write optimization report");
  }

  // Commit only after every population passed validation.
  for(size_t i=1;i<count;++i)
  {
    m_Volumes[i]=float(global[i].volume*cellVolume);
    const auto& e=global[i].e;
    std::copy(e.begin(),e.end(),m_FeatureEulerAngles+3*i);
    FOrientArrayType q(4);
    FOrientTransformsType::eu2qu(FOrientArrayType(e[0],e[1],e[2]),q);
    QuaternionMathF::Copy(q.toQuaternion(),reinterpret_cast<QuatF*>(m_AvgQuats)[i]);
  }
  for(size_t k=0;k<cells;++k)
    std::copy_n(m_FeatureEulerAngles+3*size_t(m_FeatureIds[k]),3,m_CellEulerAngles+3*k);
  std::copy_n(m_CrystalStructures,phases,m_SyntheticCrystalStructures);
}
