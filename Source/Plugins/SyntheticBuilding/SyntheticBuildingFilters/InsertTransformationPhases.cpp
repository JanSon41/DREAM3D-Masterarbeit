/* ============================================================================
 * Copyright (c) 2011 Michael A. Jackson (BlueQuartz Software)
 * Copyright (c) 2011 Dr. Michael A. Groeber (US Air Force Research Laboratories)
 * Copyright (c) 2015 Dr. Joseph C. Tucker (UES, Inc.)
 * Copyright (c) 2014 Sudipto Mandal & Prof. Anthony D. Rollett (Carnegie Mellon
 * University)
 * All rights reserved.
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
 * Neither the name of Joseph C. Tucker, Michael A. Groeber, Michael A. Jackson,
 * Sudipto Mandal, Anthony D. Rollett, UES, Inc., the US Air Force, BlueQuartz
 * Software, Carnegie Mellon University nor the names of its contributors may be
 * used to endorse or promote products derived from this software without specific
 * prior written permission.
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
 *  This code was written under United States Air Force Contract number
 *     FA8650-07-D-5800 and FA8650-10-D-5226 and The Boeing Company
 *
 * ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~ */

#include "InsertTransformationPhases.h"
#include "SIMPLib/FilterParameters/IntFilterParameter.h"

#include <QtCore/QFileInfo>
#include <QtCore/QFile>
#include <QtCore/QDir>

#include "SIMPLib/Common/Constants.h"
#include "SIMPLib/FilterParameters/AbstractFilterParametersReader.h"
#include "SIMPLib/FilterParameters/AttributeMatrixSelectionFilterParameter.h"
#include "SIMPLib/FilterParameters/ChoiceFilterParameter.h"
#include "SIMPLib/FilterParameters/DataArrayCreationFilterParameter.h"
#include "SIMPLib/FilterParameters/DataArraySelectionFilterParameter.h"
#include "SIMPLib/FilterParameters/FloatFilterParameter.h"
#include "SIMPLib/FilterParameters/FloatVec3FilterParameter.h"
#include "SIMPLib/FilterParameters/IntFilterParameter.h"
#include "SIMPLib/FilterParameters/LinkedBooleanFilterParameter.h"
#include "SIMPLib/FilterParameters/SeparatorFilterParameter.h"
#include "SIMPLib/FilterParameters/StringFilterParameter.h"
#include "SIMPLib/Geometry/ImageGeom.h"
#include "SIMPLib/Math/MatrixMath.h"
#include "SIMPLib/Math/SIMPLibMath.h"
#include "SIMPLib/Math/SIMPLibRandom.h"

#include "OrientationLib/OrientationMath/OrientationArray.hpp"
#include "OrientationLib/OrientationMath/OrientationTransforms.hpp"
#include "OrientationLib/LaueOps/LaueOps.h"

#include "SyntheticBuilding/SyntheticBuildingConstants.h"
#include "SyntheticBuilding/SyntheticBuildingVersion.h"

#include "EbsdLib/EbsdConstants.h"


#define ERROR_TXT_OUT 1
#define ERROR_TXT_OUT1 1

const static float m_pi = static_cast<float>(std::acos(-1.));

QTextStream& operator<< (QTextStream& os, const ShapeType::Type& value) {
  os << static_cast<ShapeType::EnumType>(value);
  return os;
}

// -----------------------------------------------------------------------------
//
// -----------------------------------------------------------------------------
InsertTransformationPhases::InsertTransformationPhases()
: m_PlateSeed(-1)
, m_ParentPhase(1)
, m_TransCrystalStruct(Ebsd::CrystalStructure::UnknownCrystalStructure)
, m_TransformationPhaseMisorientation(60.0f)
, m_DefineHabitPlane(true)
, m_UseAllVariants(true)
, m_CoherentFrac(1.0f)
, m_TransformationPhaseThickness(0.2f)
, m_NumTransformationPhasesPerFeature(1)
, m_PeninsulaFrac(0.0f)
, m_StatsGenCellEnsembleAttributeMatrixPath(SIMPL::Defaults::StatsGenerator, SIMPL::Defaults::CellEnsembleAttributeMatrixName, "")
, m_CellFeatureAttributeMatrixName(SIMPL::Defaults::SyntheticVolumeDataContainerName, SIMPL::Defaults::CellFeatureAttributeMatrixName, "")
, m_FeatureIdsArrayPath(SIMPL::Defaults::SyntheticVolumeDataContainerName, SIMPL::Defaults::CellAttributeMatrixName, SIMPL::CellData::FeatureIds)
, m_CellEulerAnglesArrayPath(SIMPL::Defaults::SyntheticVolumeDataContainerName, SIMPL::Defaults::CellAttributeMatrixName, SIMPL::CellData::EulerAngles)
, m_CellPhasesArrayPath(SIMPL::Defaults::SyntheticVolumeDataContainerName, SIMPL::Defaults::CellAttributeMatrixName, SIMPL::CellData::Phases)
, m_AvgQuatsArrayPath(SIMPL::Defaults::SyntheticVolumeDataContainerName, SIMPL::Defaults::CellFeatureAttributeMatrixName, SIMPL::FeatureData::AvgQuats)
, m_CentroidsArrayPath(SIMPL::Defaults::SyntheticVolumeDataContainerName, SIMPL::Defaults::CellFeatureAttributeMatrixName, SIMPL::FeatureData::Centroids)
, m_EquivalentDiametersArrayPath(SIMPL::Defaults::SyntheticVolumeDataContainerName, SIMPL::Defaults::CellFeatureAttributeMatrixName, SIMPL::FeatureData::EquivalentDiameters)
, m_FeatureEulerAnglesArrayPath(SIMPL::Defaults::SyntheticVolumeDataContainerName, SIMPL::Defaults::CellFeatureAttributeMatrixName, SIMPL::FeatureData::EulerAngles)
, m_FeaturePhasesArrayPath(SIMPL::Defaults::SyntheticVolumeDataContainerName, SIMPL::Defaults::CellFeatureAttributeMatrixName, SIMPL::FeatureData::Phases)
, m_FeatureParentIdsArrayName(SIMPL::FeatureData::ParentIds)
, m_NumFeaturesPerParentArrayPath(SIMPL::Defaults::SyntheticVolumeDataContainerName, SIMPL::Defaults::CellFeatureAttributeMatrixName, SIMPL::FeatureData::NumFeaturesPerParent)
, m_CrystalStructuresArrayPath(SIMPL::Defaults::StatsGenerator, SIMPL::Defaults::CellEnsembleAttributeMatrixName, SIMPL::EnsembleData::CrystalStructures)
, m_PhaseTypesArrayPath(SIMPL::Defaults::StatsGenerator, SIMPL::Defaults::CellEnsembleAttributeMatrixName, SIMPL::EnsembleData::PhaseTypes)
, m_ShapeTypesArrayPath(SIMPL::Defaults::StatsGenerator, SIMPL::Defaults::CellEnsembleAttributeMatrixName, SIMPL::EnsembleData::ShapeTypes)
, m_NumFeaturesArrayPath(SIMPL::Defaults::SyntheticVolumeDataContainerName, SIMPL::Defaults::CellEnsembleAttributeMatrixName, SIMPL::EnsembleData::NumFeatures)
{
  m_OrientationOps = LaueOps::getOrientationOpsQVector();
  m_TransformationPhaseHabitPlane.x = 1.0f;
  m_TransformationPhaseHabitPlane.y = 1.0f;
  m_TransformationPhaseHabitPlane.z = 1.0f;
}

// -----------------------------------------------------------------------------
//
// -----------------------------------------------------------------------------
InsertTransformationPhases::~InsertTransformationPhases() = default;

// -----------------------------------------------------------------------------
//
// -----------------------------------------------------------------------------
void InsertTransformationPhases::setupFilterParameters()
{
  FilterParameterVector parameters;
  parameters.push_back(SIMPL_NEW_INTEGER_FP("Plate Seed (-1 = clock)", PlateSeed, FilterParameter::Parameter, InsertTransformationPhases));
  parameters.push_back(SIMPL_NEW_INTEGER_FP("Parent Phase", ParentPhase, FilterParameter::Parameter, InsertTransformationPhases));
  {
    ChoiceFilterParameter::Pointer option = ChoiceFilterParameter::New();
    option->setHumanLabel("Transformation Phase Crystal Structure");
    option->setPropertyName("TransCrystalStruct");
    option->setSetterCallback(SIMPL_BIND_SETTER(InsertTransformationPhases, this, TransCrystalStruct));
    option->setGetterCallback(SIMPL_BIND_GETTER(InsertTransformationPhases, this, TransCrystalStruct));
    // The choices here are IN ORDER of the enumerations from the EBSDLib. DO NOT CHANGE THE ORDER.
    QVector<QString> choices = QVector<QString>::fromStdVector(LaueOps::GetLaueNames());
    choices.pop_back(); // Remove the last name because we don't need it.
    option->setCategory(FilterParameter::Parameter);
    option->setChoices(choices);
    parameters.push_back(option);
  }
  parameters.push_back(SIMPL_NEW_FLOAT_FP("Transformation Phase Misorientation", TransformationPhaseMisorientation, FilterParameter::Parameter, InsertTransformationPhases));
  QStringList linkedProps1;
  linkedProps1 << "TransformationPhaseHabitPlane" << "UseAllVariants";
  parameters.push_back(SIMPL_NEW_LINKED_BOOL_FP("Define Habit Plane", DefineHabitPlane, FilterParameter::Parameter, InsertTransformationPhases, linkedProps1));
  parameters.push_back(SIMPL_NEW_FLOAT_VEC3_FP("Transformation Phase Habit Plane", TransformationPhaseHabitPlane, FilterParameter::Parameter, InsertTransformationPhases));

  QStringList linkedProps2("CoherentFrac");
  parameters.push_back(SIMPL_NEW_LINKED_BOOL_FP("Use All Variants", UseAllVariants, FilterParameter::Parameter, InsertTransformationPhases, linkedProps2));
  parameters.push_back(SIMPL_NEW_FLOAT_FP("Coherent Fraction", CoherentFrac, FilterParameter::Parameter, InsertTransformationPhases));
  parameters.push_back(SIMPL_NEW_FLOAT_FP("Transformation Phase Thickness", TransformationPhaseThickness, FilterParameter::Parameter, InsertTransformationPhases));
  parameters.push_back(SIMPL_NEW_INTEGER_FP("Average Number Of Transformation Phases Per Feature", NumTransformationPhasesPerFeature, FilterParameter::Parameter, InsertTransformationPhases));
  parameters.push_back(SIMPL_NEW_FLOAT_FP("Peninsula Transformation Phase Fraction", PeninsulaFrac, FilterParameter::Parameter, InsertTransformationPhases));


  parameters.push_back(SeparatorFilterParameter::New("Cell Data", FilterParameter::RequiredArray));
  {
    DataArraySelectionFilterParameter::RequirementType req = DataArraySelectionFilterParameter::CreateRequirement(SIMPL::TypeNames::Int32, 1, AttributeMatrix::Type::Cell, IGeometry::Type::Any);
    parameters.push_back(SIMPL_NEW_DA_SELECTION_FP("Feature Ids", FeatureIdsArrayPath, FilterParameter::RequiredArray, InsertTransformationPhases, req));
  }
  {
    DataArraySelectionFilterParameter::RequirementType req = DataArraySelectionFilterParameter::CreateRequirement(SIMPL::TypeNames::Float, 3, AttributeMatrix::Type::Cell, IGeometry::Type::Any);
    parameters.push_back(SIMPL_NEW_DA_SELECTION_FP("Euler Angles", CellEulerAnglesArrayPath, FilterParameter::RequiredArray, InsertTransformationPhases, req));
  }
  {
    DataArraySelectionFilterParameter::RequirementType req = DataArraySelectionFilterParameter::CreateRequirement(SIMPL::TypeNames::Int32, 1, AttributeMatrix::Type::Cell, IGeometry::Type::Any);
    parameters.push_back(SIMPL_NEW_DA_SELECTION_FP("Phases", CellPhasesArrayPath, FilterParameter::RequiredArray, InsertTransformationPhases, req));
  }

  parameters.push_back(SeparatorFilterParameter::New("Cell Feature Data", FilterParameter::RequiredArray));
  {
    AttributeMatrixSelectionFilterParameter::RequirementType req = AttributeMatrixSelectionFilterParameter::CreateRequirement(AttributeMatrix::Type::CellFeature, IGeometry::Type::Any);
    parameters.push_back(SIMPL_NEW_AM_SELECTION_FP("Cell Feature Attribute Matrix", CellFeatureAttributeMatrixName, FilterParameter::RequiredArray, InsertTransformationPhases, req));
  }
  {
    DataArraySelectionFilterParameter::RequirementType req = DataArraySelectionFilterParameter::CreateCategoryRequirement(SIMPL::Defaults::AnyPrimitive, 3, AttributeMatrix::Category::Feature);
    parameters.push_back(SIMPL_NEW_DA_SELECTION_FP("Average Euler Angles", FeatureEulerAnglesArrayPath, FilterParameter::RequiredArray, InsertTransformationPhases, req));
  }
  {
    DataArraySelectionFilterParameter::RequirementType req = DataArraySelectionFilterParameter::CreateCategoryRequirement(SIMPL::Defaults::AnyPrimitive, 4, AttributeMatrix::Category::Feature);
    parameters.push_back(SIMPL_NEW_DA_SELECTION_FP("Average Quaternions", AvgQuatsArrayPath, FilterParameter::RequiredArray, InsertTransformationPhases, req));
  }
  {
    DataArraySelectionFilterParameter::RequirementType req = DataArraySelectionFilterParameter::CreateCategoryRequirement(SIMPL::Defaults::AnyPrimitive, 3, AttributeMatrix::Category::Feature);
    parameters.push_back(SIMPL_NEW_DA_SELECTION_FP("Centroids", CentroidsArrayPath, FilterParameter::RequiredArray, InsertTransformationPhases, req));
  }
  {
    DataArraySelectionFilterParameter::RequirementType req = DataArraySelectionFilterParameter::CreateCategoryRequirement(SIMPL::Defaults::AnyPrimitive, 1, AttributeMatrix::Category::Feature);
    parameters.push_back(SIMPL_NEW_DA_SELECTION_FP("Equivalent Diameters", EquivalentDiametersArrayPath, FilterParameter::RequiredArray, InsertTransformationPhases, req));
  }
  {
    DataArraySelectionFilterParameter::RequirementType req = DataArraySelectionFilterParameter::CreateCategoryRequirement(SIMPL::Defaults::AnyPrimitive, 1, AttributeMatrix::Category::Feature);
    parameters.push_back(SIMPL_NEW_DA_SELECTION_FP("Phases", FeaturePhasesArrayPath, FilterParameter::RequiredArray, InsertTransformationPhases, req));
  }

  parameters.push_back(SeparatorFilterParameter::New("Cell Ensemble Data", FilterParameter::RequiredArray));
  {
    AttributeMatrixSelectionFilterParameter::RequirementType req = AttributeMatrixSelectionFilterParameter::CreateRequirement(AttributeMatrix::Type::CellEnsemble, IGeometry::Type::Any);
    parameters.push_back(SIMPL_NEW_AM_SELECTION_FP("Cell Ensemble Attribute Matrix", StatsGenCellEnsembleAttributeMatrixPath, FilterParameter::RequiredArray, InsertTransformationPhases, req));
  }
  {
    DataArraySelectionFilterParameter::RequirementType req = DataArraySelectionFilterParameter::CreateCategoryRequirement(SIMPL::Defaults::AnyPrimitive, 1, AttributeMatrix::Category::Ensemble);
    parameters.push_back(SIMPL_NEW_DA_SELECTION_FP("Crystal Structures", CrystalStructuresArrayPath, FilterParameter::RequiredArray, InsertTransformationPhases, req));
  }
  {
    DataArraySelectionFilterParameter::RequirementType req = DataArraySelectionFilterParameter::CreateCategoryRequirement(SIMPL::Defaults::AnyPrimitive, 1, AttributeMatrix::Category::Ensemble);
    parameters.push_back(SIMPL_NEW_DA_SELECTION_FP("Phase Types", PhaseTypesArrayPath, FilterParameter::RequiredArray, InsertTransformationPhases, req));
  }
  {
    DataArraySelectionFilterParameter::RequirementType req = DataArraySelectionFilterParameter::CreateCategoryRequirement(SIMPL::Defaults::AnyPrimitive, 1, AttributeMatrix::Category::Ensemble);
    parameters.push_back(SIMPL_NEW_DA_SELECTION_FP("Shape Types", ShapeTypesArrayPath, FilterParameter::RequiredArray, InsertTransformationPhases, req));
  }
  {
    DataArraySelectionFilterParameter::RequirementType req = DataArraySelectionFilterParameter::CreateCategoryRequirement(SIMPL::Defaults::AnyPrimitive, 1, AttributeMatrix::Category::Ensemble);
    parameters.push_back(SIMPL_NEW_DA_SELECTION_FP("Number of Features", NumFeaturesArrayPath, FilterParameter::RequiredArray, InsertTransformationPhases, req));
  }

  parameters.push_back(SeparatorFilterParameter::New("Cell Feature Data", FilterParameter::CreatedArray));
  parameters.push_back(SIMPL_NEW_STRING_FP("Parent Ids", FeatureParentIdsArrayName, FilterParameter::CreatedArray, InsertTransformationPhases));
  {
    DataArrayCreationFilterParameter::RequirementType req = DataArrayCreationFilterParameter::CreateRequirement(AttributeMatrix::Category::Feature);
    parameters.push_back(SIMPL_NEW_DA_CREATION_FP("Number of Features Per Parent", NumFeaturesPerParentArrayPath, FilterParameter::CreatedArray, InsertTransformationPhases, req));
  }

  setFilterParameters(parameters);
}

// -----------------------------------------------------------------------------
//
// -----------------------------------------------------------------------------
void InsertTransformationPhases::readFilterParameters(AbstractFilterParametersReader* reader, int index)
{
  reader->openFilterGroup(this, index);
  setPlateSeed(reader->readValue("PlateSeed", -1));
  setParentPhase(reader->readValue("ParentPhase", getParentPhase()) );
  setTransCrystalStruct(reader->readValue("TransCrystalStruct", getTransCrystalStruct()) );
  setTransformationPhaseMisorientation(reader->readValue("TransformationPhaseMisorientation", getTransformationPhaseMisorientation()) );
  setDefineHabitPlane(reader->readValue("DefineHabitPlane", getDefineHabitPlane()) );
  setTransformationPhaseHabitPlane(reader->readFloatVec3("TransformationPhaseHabitPlane", getTransformationPhaseHabitPlane()) );
  setUseAllVariants(reader->readValue("UseAllVariants", getUseAllVariants()) );
  setCoherentFrac(reader->readValue("CoherentFrac", getCoherentFrac()) );
  setTransformationPhaseThickness(reader->readValue("TransformationPhaseThickness", getTransformationPhaseThickness()) );
  setNumTransformationPhasesPerFeature(reader->readValue("NumTransformationPhasesPerFeature", getNumTransformationPhasesPerFeature()) );
  setPeninsulaFrac(reader->readValue("PeninsulaFrac", getPeninsulaFrac()) );

  setStatsGenCellEnsembleAttributeMatrixPath(reader->readDataArrayPath("StatsGenCellEnsembleAttributeMatrixPath", getStatsGenCellEnsembleAttributeMatrixPath()));
  setCellFeatureAttributeMatrixName(reader->readDataArrayPath("CellFeatureAttributeMatrixName", getCellFeatureAttributeMatrixName()));
  setFeatureIdsArrayPath(reader->readDataArrayPath("FeatureIdsArrayPath", getFeatureIdsArrayPath() ) );
  setCellEulerAnglesArrayPath(reader->readDataArrayPath("CellEulerAnglesArrayPath", getCellEulerAnglesArrayPath() ) );
  setCentroidsArrayPath(reader->readDataArrayPath("CentroidsArrayPath", getCentroidsArrayPath() ) );
  setEquivalentDiametersArrayPath(reader->readDataArrayPath("EquivalentDiametersArrayPath", getEquivalentDiametersArrayPath() ) );
  setFeatureEulerAnglesArrayPath(reader->readDataArrayPath("FeatureEulerAnglesArrayPath", getFeatureEulerAnglesArrayPath() ) );
  setFeaturePhasesArrayPath(reader->readDataArrayPath("FeaturePhasesArrayPath", getFeaturePhasesArrayPath() ) );
  setFeatureParentIdsArrayName(reader->readString("FeatureParentIdsArrayName", getFeatureParentIdsArrayName() ) );
  setNumFeaturesPerParentArrayPath(reader->readDataArrayPath("NumFeaturesPerParentArrayPath", getNumFeaturesPerParentArrayPath()));
  setCrystalStructuresArrayPath(reader->readDataArrayPath("CrystalStructuresArrayPath", getCrystalStructuresArrayPath() ) );
  setPhaseTypesArrayPath(reader->readDataArrayPath("PhaseTypesArrayPath", getPhaseTypesArrayPath() ) );
  setShapeTypesArrayPath(reader->readDataArrayPath("ShapeTypesArrayPath", getShapeTypesArrayPath() ) );
  setNumFeaturesArrayPath(reader->readDataArrayPath("NumFeaturesArrayPath", getNumFeaturesArrayPath() ) );
  reader->closeFilterGroup();
}

// -----------------------------------------------------------------------------
//
// -----------------------------------------------------------------------------
void InsertTransformationPhases::updateFeatureInstancePointers()
{
  setErrorCondition(0);
  setWarningCondition(0);

  if(nullptr != m_AvgQuatsPtr.lock())                   /* Validate the Weak Pointer wraps a non-nullptr pointer to a DataArray<T> object */
  { m_AvgQuats = m_AvgQuatsPtr.lock()->getPointer(0); } /* Now assign the raw pointer to data from the DataArray<T> object */
  if(nullptr != m_CentroidsPtr.lock())                  /* Validate the Weak Pointer wraps a non-nullptr pointer to a DataArray<T> object */
  { m_Centroids = m_CentroidsPtr.lock()->getPointer(0); } /* Now assign the raw pointer to data from the DataArray<T> object */
  if(nullptr != m_FeatureEulerAnglesPtr.lock())           /* Validate the Weak Pointer wraps a non-nullptr pointer to a DataArray<T> object */
  { m_FeatureEulerAngles = m_FeatureEulerAnglesPtr.lock()->getPointer(0); } /* Now assign the raw pointer to data from the DataArray<T> object */
  if(nullptr != m_EquivalentDiametersPtr.lock())                            /* Validate the Weak Pointer wraps a non-nullptr pointer to a DataArray<T> object */
  { m_EquivalentDiameters = m_EquivalentDiametersPtr.lock()->getPointer(0); } /* Now assign the raw pointer to data from the DataArray<T> object */
  if(nullptr != m_FeaturePhasesPtr.lock())                                    /* Validate the Weak Pointer wraps a non-nullptr pointer to a DataArray<T> object */
  { m_FeaturePhases = m_FeaturePhasesPtr.lock()->getPointer(0); } /* Now assign the raw pointer to data from the DataArray<T> object */
  if(nullptr != m_FeatureParentIdsPtr.lock())                     /* Validate the Weak Pointer wraps a non-nullptr pointer to a DataArray<T> object */
  { m_FeatureParentIds = m_FeatureParentIdsPtr.lock()->getPointer(0); } /* Now assign the raw pointer to data from the DataArray<T> object */
  if(nullptr != m_NumFeaturesPerParentPtr.lock())                       /* Validate the Weak Pointer wraps a non-nullptr pointer to a DataArray<T> object */
  { m_NumFeaturesPerParent = m_NumFeaturesPerParentPtr.lock()->getPointer(0); } /* Now assign the raw pointer to data from the DataArray<T> object */
}

// -----------------------------------------------------------------------------
//
// -----------------------------------------------------------------------------
void InsertTransformationPhases::updateStatsGenEnsembleInstancePointers()
{
  setErrorCondition(0);
  setWarningCondition(0);

  if(nullptr != m_CrystalStructuresPtr.lock())                            /* Validate the Weak Pointer wraps a non-nullptr pointer to a DataArray<T> object */
  { m_CrystalStructures = m_CrystalStructuresPtr.lock()->getPointer(0); } /* Now assign the raw pointer to data from the DataArray<T> object */
  if(nullptr != m_PhaseTypesPtr.lock())                                   /* Validate the Weak Pointer wraps a non-nullptr pointer to a DataArray<T> object */
  { m_PhaseTypes = m_PhaseTypesPtr.lock()->getPointer(0); } /* Now assign the raw pointer to data from the DataArray<T> object */
  if(nullptr != m_ShapeTypesPtr.lock())                     /* Validate the Weak Pointer wraps a non-nullptr pointer to a DataArray<T> object */
  { m_ShapeTypes = m_ShapeTypesPtr.lock()->getPointer(0); } /* Now assign the raw pointer to data from the DataArray<T> object */
}

// -----------------------------------------------------------------------------
//
// -----------------------------------------------------------------------------
void InsertTransformationPhases::updateVolEnsembleInstancePointers()
{
  setErrorCondition(0);
  setWarningCondition(0);

  if(nullptr != m_NumFeaturesPtr.lock())                      /* Validate the Weak Pointer wraps a non-nullptr pointer to a DataArray<T> object */
  { m_NumFeatures = m_NumFeaturesPtr.lock()->getPointer(0); } /* Now assign the raw pointer to data from the DataArray<T> object */
}

// -----------------------------------------------------------------------------
//
// -----------------------------------------------------------------------------
void InsertTransformationPhases::initialize()
{
}

// -----------------------------------------------------------------------------
//
// -----------------------------------------------------------------------------
void InsertTransformationPhases::dataCheck()
{
  DataArrayPath tempPath;
  setErrorCondition(0);
  setWarningCondition(0);

  DataContainer::Pointer m = getDataContainerArray()->getPrereqDataContainer(this, m_FeatureIdsArrayPath.getDataContainerName(), false);
  if(getErrorCondition() < 0 || m == nullptr) { return; }

  const auto dca = getDataContainerArray();
  const auto stats = dca->getAttributeMatrix(getStatsGenCellEnsembleAttributeMatrixPath());
  const auto vol = dca->getAttributeMatrix(getNumFeaturesArrayPath());
  const auto feat = dca->getAttributeMatrix(getFeaturePhasesArrayPath());
  const auto cell = dca->getAttributeMatrix(getFeatureIdsArrayPath());
  const auto& h = m_TransformationPhaseHabitPlane;
  if(!stats || !feat || !vol || !cell ||
     dca->getAttributeMatrix(getCrystalStructuresArrayPath())!=stats ||
     dca->getAttributeMatrix(getShapeTypesArrayPath())!=stats ||
     dca->getAttributeMatrix(getPhaseTypesArrayPath())!=stats ||
     dca->getAttributeMatrix(getCellFeatureAttributeMatrixName())!=feat ||
     dca->getAttributeMatrix(getAvgQuatsArrayPath())!=feat ||
     dca->getAttributeMatrix(getFeatureEulerAnglesArrayPath())!=feat ||
     dca->getAttributeMatrix(getEquivalentDiametersArrayPath())!=feat ||
     dca->getAttributeMatrix(getCentroidsArrayPath())!=feat ||
     dca->getAttributeMatrix(getCellEulerAnglesArrayPath())!=cell ||
     dca->getAttributeMatrix(getCellPhasesArrayPath())!=cell ||
     getFeatureIdsArrayPath().getDataContainerName()!=getFeaturePhasesArrayPath().getDataContainerName())
  {
    setErrorCondition(-81001);
    notifyErrorMessage(getHumanLabel(),"Select consistent cell, feature, statistics and volume matrices",-81001);
    return;
  }
  if(m_ParentPhase<=0 || m_TransCrystalStruct<0 || m_TransCrystalStruct>10 ||
     !m_DefineHabitPlane || m_CoherentFrac!=1 || m_PeninsulaFrac!=0 ||
     !std::isfinite(h.x+h.y+h.z) || !(h.x*h.x+h.y*h.y+h.z*h.z>0) ||
     !(m_TransformationPhaseThickness>0 && m_TransformationPhaseThickness<=1) ||
     !(m_TransformationPhaseMisorientation>=0 && m_TransformationPhaseMisorientation<=180) ||
     m_NumTransformationPhasesPerFeature<0 || m_NumTransformationPhasesPerFeature>10000)
  {
    setErrorCondition(-81002);
    notifyErrorMessage(getHumanLabel(),"Experimental coherent plates only. Check parent, symmetry, nonzero habit plane, angle (0..180), thickness (0..1], count, coherent fraction 1 and peninsula fraction 0.",-81002);
    return;
  }

  ImageGeom::Pointer image = m->getPrereqGeometry<ImageGeom, AbstractFilter>(this);
  if(getErrorCondition() < 0 || nullptr == image.get()) { return; }

  QVector<size_t> dims(1, 1);
  // Cell Data
  m_FeatureIdsPtr = getDataContainerArray()->getPrereqArrayFromPath<DataArray<int32_t>, AbstractFilter>(this, getFeatureIdsArrayPath(), dims); /* Assigns the shared_ptr<> to an instance variable that is a weak_ptr<> */
  if(nullptr != m_FeatureIdsPtr.lock())                     /* Validate the Weak Pointer wraps a non-nullptr pointer to a DataArray<T> object */
  { m_FeatureIds = m_FeatureIdsPtr.lock()->getPointer(0); } /* Now assign the raw pointer to data from the DataArray<T> object */

  dims[0] = 3;
  m_CellEulerAnglesPtr = getDataContainerArray()->getPrereqArrayFromPath<DataArray<float>, AbstractFilter>(this, getCellEulerAnglesArrayPath(), dims); /* Assigns the shared_ptr<> to an instance variable that is a weak_ptr<> */
  if(nullptr != m_CellEulerAnglesPtr.lock())                          /* Validate the Weak Pointer wraps a non-nullptr pointer to a DataArray<T> object */
  { m_CellEulerAngles = m_CellEulerAnglesPtr.lock()->getPointer(0); } /* Now assign the raw pointer to data from the DataArray<T> object */

  dims[0] = 1;
  m_CellPhasesPtr = getDataContainerArray()->getPrereqArrayFromPath<Int32ArrayType, AbstractFilter>(this, getCellPhasesArrayPath(), dims); /* Assigns the shared_ptr<> to an instance variable that is a weak_ptr<> */
  if(nullptr != m_CellEulerAnglesPtr.lock())                /* Validate the Weak Pointer wraps a non-nullptr pointer to a DataArray<T> object */
  { m_CellPhases = m_CellPhasesPtr.lock()->getPointer(0); } /* Now assign the raw pointer to data from the DataArray<T> object */

  // Feature Data
  dims[0] = 4;
  m_AvgQuatsPtr = getDataContainerArray()->getPrereqArrayFromPath<DataArray<float>, AbstractFilter>(this, getAvgQuatsArrayPath(), dims); /* Assigns the shared_ptr<> to an instance variable that is a weak_ptr<> */
  if(nullptr != m_AvgQuatsPtr.lock())                   /* Validate the Weak Pointer wraps a non-nullptr pointer to a DataArray<T> object */
  { m_AvgQuats = m_AvgQuatsPtr.lock()->getPointer(0); } /* Now assign the raw pointer to data from the DataArray<T> object */

  dims[0] = 1;
  m_EquivalentDiametersPtr = getDataContainerArray()->getPrereqArrayFromPath<DataArray<float>, AbstractFilter>(this, getEquivalentDiametersArrayPath(), dims); /* Assigns the shared_ptr<> to an instance variable that is a weak_ptr<> */
  if(nullptr != m_EquivalentDiametersPtr.lock())                              /* Validate the Weak Pointer wraps a non-nullptr pointer to a DataArray<T> object */
  { m_EquivalentDiameters = m_EquivalentDiametersPtr.lock()->getPointer(0); } /* Now assign the raw pointer to data from the DataArray<T> object */

  dims[0] = 3;
  m_CentroidsPtr = getDataContainerArray()->getPrereqArrayFromPath<DataArray<float>, AbstractFilter>(this, getCentroidsArrayPath(), dims); /* Assigns the shared_ptr<> to an instance variable that is a weak_ptr<> */
  if(nullptr != m_CentroidsPtr.lock())                    /* Validate the Weak Pointer wraps a non-nullptr pointer to a DataArray<T> object */
  { m_Centroids = m_CentroidsPtr.lock()->getPointer(0); } /* Now assign the raw pointer to data from the DataArray<T> object */

  m_FeatureEulerAnglesPtr = getDataContainerArray()->getPrereqArrayFromPath<DataArray<float>, AbstractFilter>(this, getFeatureEulerAnglesArrayPath(), dims); /* Assigns the shared_ptr<> to an instance variable that is a weak_ptr<> */
  if(nullptr != m_FeatureEulerAnglesPtr.lock())                             /* Validate the Weak Pointer wraps a non-nullptr pointer to a DataArray<T> object */
  { m_FeatureEulerAngles = m_FeatureEulerAnglesPtr.lock()->getPointer(0); } /* Now assign the raw pointer to data from the DataArray<T> object */

  dims[0] = 1;
  m_FeaturePhasesPtr = getDataContainerArray()->getPrereqArrayFromPath<DataArray<int32_t>, AbstractFilter>(this, getFeaturePhasesArrayPath(), dims); /* Assigns the shared_ptr<> to an instance variable that is a weak_ptr<> */
  if(nullptr != m_FeaturePhasesPtr.lock())                        /* Validate the Weak Pointer wraps a non-nullptr pointer to a DataArray<T> object */
  { m_FeaturePhases = m_FeaturePhasesPtr.lock()->getPointer(0); } /* Now assign the raw pointer to data from the DataArray<T> object */

  // New Feature Data

  tempPath.update(getCellFeatureAttributeMatrixName().getDataContainerName(), getCellFeatureAttributeMatrixName().getAttributeMatrixName(), getFeatureParentIdsArrayName() );
  m_FeatureParentIdsPtr = getDataContainerArray()->createNonPrereqArrayFromPath<DataArray<int32_t>, AbstractFilter, int32_t>(this, tempPath, -1, dims); /* Assigns the shared_ptr<> to an instance variable that is a weak_ptr<> */
  if(nullptr != m_FeatureParentIdsPtr.lock())                           /* Validate the Weak Pointer wraps a non-nullptr pointer to a DataArray<T> object */
  { m_FeatureParentIds = m_FeatureParentIdsPtr.lock()->getPointer(0); } /* Now assign the raw pointer to data from the DataArray<T> object */

  tempPath.update(getCellFeatureAttributeMatrixName().getDataContainerName(), getCellFeatureAttributeMatrixName().getAttributeMatrixName(), getNumFeaturesPerParentArrayPath().getDataArrayName());
  m_NumFeaturesPerParentPtr = getDataContainerArray()->createNonPrereqArrayFromPath<DataArray<int32_t>, AbstractFilter, int32_t>(this, tempPath, 0, dims); /* Assigns the shared_ptr<> to an instance variable that is a weak_ptr<> */
  if(nullptr != m_NumFeaturesPerParentPtr.lock())                               /* Validate the Weak Pointer wraps a non-nullptr pointer to a DataArray<T> object */
  { m_NumFeaturesPerParent = m_NumFeaturesPerParentPtr.lock()->getPointer(0); } /* Now assign the raw pointer to data from the DataArray<T> object */

  // Ensemble Data
  m_CrystalStructuresPtr = getDataContainerArray()->getPrereqArrayFromPath<DataArray<unsigned int>, AbstractFilter>(this, getCrystalStructuresArrayPath(), dims); /* Assigns the shared_ptr<> to an instance variable that is a weak_ptr<> */
  if(nullptr != m_CrystalStructuresPtr.lock())                            /* Validate the Weak Pointer wraps a non-nullptr pointer to a DataArray<T> object */
  { m_CrystalStructures = m_CrystalStructuresPtr.lock()->getPointer(0); } /* Now assign the raw pointer to data from the DataArray<T> object */

  m_PhaseTypesPtr = getDataContainerArray()->getPrereqArrayFromPath<DataArray<unsigned int>, AbstractFilter>(this, getPhaseTypesArrayPath(), dims); /* Assigns the shared_ptr<> to an instance variable that is a weak_ptr<> */
  if(nullptr != m_PhaseTypesPtr.lock())                     /* Validate the Weak Pointer wraps a non-nullptr pointer to a DataArray<T> object */
  { m_PhaseTypes = m_PhaseTypesPtr.lock()->getPointer(0); } /* Now assign the raw pointer to data from the DataArray<T> object */

  m_ShapeTypesPtr = getDataContainerArray()->getPrereqArrayFromPath<DataArray<ShapeType::EnumType>, AbstractFilter>(this, getShapeTypesArrayPath(), dims); /* Assigns the shared_ptr<> to an instance variable that is a weak_ptr<> */
  if(nullptr != m_ShapeTypesPtr.lock())                     /* Validate the Weak Pointer wraps a non-nullptr pointer to a DataArray<T> object */
  { m_ShapeTypes = m_ShapeTypesPtr.lock()->getPointer(0); } /* Now assign the raw pointer to data from the DataArray<T> object */

  m_NumFeaturesPtr = getDataContainerArray()->getPrereqArrayFromPath<DataArray<int32_t>, AbstractFilter>(this,  getNumFeaturesArrayPath(), dims); /* Assigns the shared_ptr<> to an instance variable that is a weak_ptr<> */
  if(nullptr != m_NumFeaturesPtr.lock())                      /* Validate the Weak Pointer wraps a non-nullptr pointer to a DataArray<T> object */
  { m_NumFeatures = m_NumFeaturesPtr.lock()->getPointer(0); } /* Now assign the raw pointer to data from the DataArray<T> object */
}

// -----------------------------------------------------------------------------
//
// -----------------------------------------------------------------------------
void InsertTransformationPhases::preflight()
{
  setInPreflight(true);
  Q_EMIT preflightAboutToExecute();
  Q_EMIT updateFilterParameters(this);
  dataCheck();
  Q_EMIT preflightExecuted();

  AttributeMatrix::Pointer attrMat = getDataContainerArray()->getAttributeMatrix(getFeaturePhasesArrayPath());
  if(attrMat == nullptr) { setInPreflight(false); return; }

  setInPreflight(false);
}

// -----------------------------------------------------------------------------
//
// -----------------------------------------------------------------------------
void InsertTransformationPhases::execute()
{
  setErrorCondition(0);
  setWarningCondition(0);
  dataCheck();
  if(getErrorCondition() < 0)
  {
    return;
  }

  QString msg;
  QTextStream ss(&msg);
  ss << getHumanLabel() << " is an experimental filter that may or may *not* give the correct results. Use at your own risk";
  notifyWarningMessage(getHumanLabel(), msg, 1);

  m_NormalizedTransformationPhaseHabitPlane = m_TransformationPhaseHabitPlane;
  m_NormalizedTransformationPhaseHabitPlane.normalize();

  //DataContainer::Pointer m = getDataContainerArray()->getDataContainer(getFeatureIdsArrayPath().getDataContainerName());
  DataContainerArray::Pointer dca = getDataContainerArray();

  // defining separate ensemble attribute matrix for statsgen & vol
  AttributeMatrix::Pointer statsGenAttrMat = dca->getAttributeMatrix(getStatsGenCellEnsembleAttributeMatrixPath());
  AttributeMatrix::Pointer volAttrMat = dca->getAttributeMatrix(getNumFeaturesArrayPath());

  size_t totalFeatures = m_FeaturePhasesPtr.lock()->getNumberOfTuples();
  size_t numensembles = m_PhaseTypesPtr.lock()->getNumberOfTuples();

  // resizing statsgen attribute matrix to add new phase info
  auto image = dca->getDataContainer(getFeatureIdsArrayPath().getDataContainerName())->getGeometryAs<ImageGeom>();
  const size_t cells = image->getNumberOfElements();
  if(size_t(m_ParentPhase)>=numensembles || m_CrystalStructures[m_ParentPhase]!=Ebsd::CrystalStructure::Cubic_High ||
     m_NumFeaturesPtr.lock()->getNumberOfTuples()!=numensembles ||
     cells!=m_FeatureIdsPtr.lock()->getNumberOfTuples() || cells>size_t(INT32_MAX)-1)
  {
    setErrorCondition(-81003);
    notifyErrorMessage(getHumanLabel(),"Check cubic parent phase, ensemble counts and image size",-81003);
    return;
  }
  for(size_t i=0;i<cells;++i)
  {
    int id=m_FeatureIds[i];
    if(id<=0 || size_t(id)>=totalFeatures || m_FeaturePhases[id]<=0 ||
       size_t(m_FeaturePhases[id])>=numensembles || m_CellPhases[i]!=m_FeaturePhases[id])
    {
      setErrorCondition(-81004);
      notifyErrorMessage(getHumanLabel(),"Expected positive grain IDs and consistent phases",-81004);
      return;
    }
  }
  QVector<size_t> tDims(1, numensembles + 1);
  statsGenAttrMat->resizeAttributeArrays(tDims);
  updateStatsGenEnsembleInstancePointers();

  // hard-coded to the below stats for now
  m_CrystalStructures[numensembles] = static_cast<uint32_t>(m_TransCrystalStruct);
  m_PhaseTypes[numensembles] = static_cast<PhaseType::EnumType>(PhaseType::Type::Transformation);
  m_ShapeTypes[numensembles] = static_cast<ShapeType::EnumType>(ShapeType::Type::Ellipsoid);

  // start insert transformation phases routine
  insertTransformationPhases();

  notifyStatusMessage(getHumanLabel(), "Placement Complete");

  // updating number of ensembles and features
  totalFeatures = m_FeaturePhasesPtr.lock()->getNumberOfTuples();
  numensembles = m_PhaseTypesPtr.lock()->getNumberOfTuples();

  // resizing vol attribute matrix
  volAttrMat->resizeAttributeArrays(tDims);
  updateVolEnsembleInstancePointers();

  // finding ensemble level number of features per phase
  auto cs = volAttrMat->getAttributeArrayAs<UInt32ArrayType>("CrystalStructures");
  if(cs) std::copy_n(m_CrystalStructures,numensembles,cs->getPointer(0));
  auto features = dca->getAttributeMatrix(getFeaturePhasesArrayPath());
  auto volumes = features->getAttributeArrayAs<FloatArrayType>("Volumes");
  auto sizes = features->getAttributeArrayAs<Int32ArrayType>("NumElements");
  std::vector<double> sums(3*totalFeatures,0);
  std::vector<int> counts(totalFeatures,0);
  for(size_t i=0;i<cells;++i)
  {
    const int id=m_FeatureIds[i];
    m_CellPhases[i]=m_FeaturePhases[id];
    std::copy_n(m_FeatureEulerAngles+3*id,3,m_CellEulerAngles+3*i);
    double xyz[3];
    image->getCoords(i,xyz);
    ++counts[id];
    for(int k=0;k<3;++k) sums[3*id+k]+=xyz[k];
  }
  float x,y,z;
  std::tie(x,y,z)=image->getResolution();
  std::fill_n(m_NumFeatures,numensembles,0);
  for(size_t i=1;i<totalFeatures;++i)
  {
    if(!counts[i]) continue;
    ++m_NumFeatures[m_FeaturePhases[i]];
    double volume=double(counts[i])*x*y*z;
    if(volumes) volumes->setValue(i,float(volume));
    if(sizes) sizes->setValue(i,counts[i]);
    m_EquivalentDiameters[i]=float(std::cbrt(6*volume/std::acos(-1.)));
    for(int k=0;k<3;++k) m_Centroids[3*i+k]=float(sums[3*i+k]/counts[i]);
  }
  setWarningCondition(81005);
  notifyWarningMessage(getHumanLabel(),"Experimental plates. Recompute neighbors, surfaces and derived shape arrays after insertion.",81005);
}

void InsertTransformationPhases::insertTransformationPhases()
{
  DataContainer::Pointer m = getDataContainerArray()->getDataContainer(getFeatureIdsArrayPath().getDataContainerName());
  SIMPL_RANDOMNG_NEW()
  if(m_PlateSeed>=0) rg.init_genrand(unsigned(m_PlateSeed));

  size_t totalFeatures = m_FeaturePhasesPtr.lock()->getNumberOfTuples();
  //int64_t totalPoints = static_cast<size_t>(m_FeatureIdsPtr.lock()->getNumberOfTuples());
  QVector<size_t> tDims(1, 1);

  // find the minimum resolution
  float xRes = 0.0f;
  float yRes = 0.0f;
  float zRes = 0.0f;
  std::tie(xRes, yRes, zRes) = m->getGeometryAs<ImageGeom>()->getResolution();
  float minRes = xRes;
  if (minRes > yRes) { minRes = yRes; }
  if (minRes > zRes) { minRes = zRes; }

  float sampleHabitPlane[3] = {0.0f};
  float crystalHabitPlane[3];
  QuatF q1{}, q2{};
  float g[3][3], gT[3][3], rotMat[3][3], newMat[3][3];
  float plateThickness = 0.0f;
  size_t numFeatures = totalFeatures;
  float d, random = 0.0f;
  float sig3 = m_TransformationPhaseMisorientation * (m_pi / 180.0f);
  float e[3];

  std::vector<float> shifts;
  size_t numTransformationPhases = 0;
  bool createdTransformationPhase = false;

  float voxelDiagonal = sqrtf(xRes * xRes + yRes * yRes + zRes * zRes);

  for (size_t curFeature = 1; curFeature < numFeatures; ++curFeature)
  {
    if (m_FeaturePhases[curFeature] == m_ParentPhase)
    {
      QuatF* avgQuats = reinterpret_cast<QuatF*>(m_AvgQuats);

      // set the grain Id to the parent Id for if/when the features get uniquely renumbered
      m_FeatureParentIds[curFeature] = static_cast<int32_t>(curFeature);

      if(m_DefineHabitPlane)
      {
        crystalHabitPlane[0] = m_NormalizedTransformationPhaseHabitPlane.x;
        crystalHabitPlane[1] = m_NormalizedTransformationPhaseHabitPlane.y;
        crystalHabitPlane[2] = m_NormalizedTransformationPhaseHabitPlane.z;
      }
      if(m_UseAllVariants)
      {
        // Uniform proper signed permutation of a cubic crystal direction.
        static const int perm[6][3]={{0,1,2},{1,2,0},{2,0,1},{0,2,1},{2,1,0},{1,0,2}};
        int p=int(6*rg.genrand_res53());
        int a=rg.genrand_res53()<.5 ? -1 : 1, b=rg.genrand_res53()<.5 ? -1 : 1;
        const int sign[3]={a,b,(p<3?1:-1)*a*b};
        float n[3]={crystalHabitPlane[0],crystalHabitPlane[1],crystalHabitPlane[2]};
        for(int k=0;k<3;++k) crystalHabitPlane[k]=sign[k]*n[perm[p][k]];
      }
      // find where the habit plane points
      QuaternionMathF::Copy(avgQuats[curFeature], q1);
      FOrientArrayType om(9);
      FOrientTransformsType::qu2om(FOrientArrayType(q1), om);
      om.toGMatrix(g);
      MatrixMath::Transpose3x3(g, gT);
      MatrixMath::Multiply3x3with3x1(gT, crystalHabitPlane, sampleHabitPlane);

      //    rotMat[0][0]=0.5774;
      //    rotMat[0][1]=0.5774;
      //    rotMat[0][2]=0.5774;
      //    rotMat[1][0]=-0.4082;
      //    rotMat[1][1]=-0.4082;
      //    rotMat[1][2]=0.8165;
      //    rotMat[2][0]=0.7071;
      //    rotMat[2][1]=-0.7071;
      //    rotMat[2][2]=0;

      // generate transformation phase orientation with a user-defined rotation about the habit plane
      FOrientTransformsType::ax2om(FOrientArrayType(crystalHabitPlane[0], crystalHabitPlane[1], crystalHabitPlane[2], sig3), om);
      om.toGMatrix(rotMat);
      MatrixMath::Multiply3x3with3x3(rotMat, g, newMat);

      // find the minimum angle
      // Preserve the actual parent-to-child relation, without a change of symmetry representative.
      FOrientArrayType eOut(e, 3);
      FOrientTransformsType::om2eu(FOrientArrayType(newMat), eOut);

      FOrientArrayType quat(4);
      FOrientTransformsType::eu2qu(eOut, quat);
      q2 = quat.toQuaternion();

      // define plate = user input fraction of eq dia centered at centroid
      // NOTE: we multiply by 0.5 because the transformation phase thickness will be established by
      // a search from both sides
      plateThickness = m_EquivalentDiameters[curFeature] * m_TransformationPhaseThickness * 0.5f;
      // if the plate thickness is less than the minimum dimension resolution,
      // then don't try to insert a transformation phase because the grain is too small and
      // the transformation phase thickness will be too small
      if (plateThickness > minRes)
      {
        // select number of transformation phases to insert per grain from 2x user input to zero
        numTransformationPhases = static_cast<size_t>(rg.genrand_res53() * double(2 * m_NumTransformationPhasesPerFeature + 1));
        shifts.resize(numTransformationPhases);
        int attempt = 0;

        // each loop represents an attempt to insert a single transformation phase (all in the same grain)
        for(size_t i = 0; i < static_cast<size_t>(numTransformationPhases); ++i)
        {
          // define the shift placement from centroid
          random = static_cast<float>(rg.genrand_res53());
          // shift defined as random (float) e[0,1] x grain's eq dia x 0.5
          // NOTE: we multiply by 0.5 because it starts at the center and we don't
          // want to run off the end of the grain
          shifts[i] = random * m_EquivalentDiameters[curFeature] * 0.5f;
          random = static_cast<float>(rg.genrand_res53());
          if (random < 0.5f) { shifts[i] = -shifts[i]; }

          // check if new transformation phase will overlap an old transformation phase
          bool conflict=false;
          for(size_t j=0;j<i;++j)
            if(std::fabs(shifts[i]-shifts[j])<=plateThickness*3+voxelDiagonal*2) conflict=true;
          if(conflict)
          {
            if(++attempt>=10) break;
            --i;
            continue;
          }
          d=-shifts[i];
          for(int k=0;k<3;++k) d-=sampleHabitPlane[k]*m_Centroids[3*curFeature+k];
          createdTransformationPhase=placeTransformationPhase(int(curFeature),sampleHabitPlane,int(totalFeatures),plateThickness,d,e);
          if(createdTransformationPhase)
          {
            tDims[0]=totalFeatures+1;
            m->getAttributeMatrix(getFeaturePhasesArrayPath().getAttributeMatrixName())->resizeAttributeArrays(tDims);
            updateFeatureInstancePointers();
            totalFeatures=transferAttributes(totalFeatures,q2,e,int(curFeature));
            ++m_NumFeaturesPerParent[curFeature];
          }
        }
      }
    }
  }
}

bool InsertTransformationPhases::placeTransformationPhase(int32_t curFeature,
                                                          float sampleHabitPlane[3],
                                                          int32_t totalFeatures,
                                                          float plateThickness,
                                                          float d,
                                                          float* euler)
{
  DataContainer::Pointer m = getDataContainerArray()->getDataContainer(getFeatureIdsArrayPath().getDataContainerName());
  auto image=m->getGeometryAs<ImageGeom>();
  size_t remaining=0;
  std::vector<size_t> selected;
  for(size_t i=0;i<image->getNumberOfElements();++i)
  {
    if(m_FeatureIds[i]!=curFeature) continue;
    double x[3];
    image->getCoords(i,x);
    double distance=d;
    for(int k=0;k<3;++k) distance+=sampleHabitPlane[k]*x[k];
    if(std::abs(distance)<plateThickness) selected.push_back(i);
    else ++remaining;
  }
  if(!remaining || selected.empty()) return false;
  for(size_t i:selected)
  {
    m_FeatureIds[i]=totalFeatures;
    std::copy_n(euler,3,m_CellEulerAngles+3*i);
    m_CellPhases[i]=int(m_PhaseTypesPtr.lock()->getNumberOfTuples()-1);
  }
  return true;
}

size_t InsertTransformationPhases::transferAttributes(size_t totalFeatures, QuatF q, float e[], int32_t curFeature)
{
  //DataContainer::Pointer m = getDataContainerArray()->getDataContainer(getFeatureIdsArrayPath().getDataContainerName());

  m_AvgQuats[4 * totalFeatures + 0] = q.x;
  m_AvgQuats[4 * totalFeatures + 1] = q.y;
  m_AvgQuats[4 * totalFeatures + 2] = q.z;
  m_AvgQuats[4 * totalFeatures + 3] = q.w;
  m_FeatureEulerAngles[3 * totalFeatures + 0] = e[0];
  m_FeatureEulerAngles[3 * totalFeatures + 1] = e[1];
  m_FeatureEulerAngles[3 * totalFeatures + 2] = e[2];
  m_FeaturePhases[totalFeatures] = static_cast<int32_t>(m_PhaseTypesPtr.lock()->getNumberOfTuples() - 1);
  m_FeatureParentIds[totalFeatures] = curFeature;
  m_NumFeaturesPerParent[totalFeatures] = 0;
  return ++totalFeatures;
}

// -----------------------------------------------------------------------------
//
// -----------------------------------------------------------------------------
AbstractFilter::Pointer InsertTransformationPhases::newFilterInstance(bool copyFilterParameters) const
{
  /*
  * ApplyToVoxelVolume
  * ApplyToSurfaceMesh
  * Origin
  */
  InsertTransformationPhases::Pointer filter = InsertTransformationPhases::New();
  if(copyFilterParameters)
  {
    copyFilterParameterInstanceVariables(filter.get());
  }
  return filter;
}

// -----------------------------------------------------------------------------
//
// -----------------------------------------------------------------------------
const QString InsertTransformationPhases::getCompiledLibraryName() const
{
  return SyntheticBuildingConstants::SyntheticBuildingBaseName;
}

// -----------------------------------------------------------------------------
//
// -----------------------------------------------------------------------------
const QString InsertTransformationPhases::getBrandingString() const
{
  return SyntheticBuildingConstants::SyntheticBuildingPluginDisplayName;
}

// -----------------------------------------------------------------------------
//
// -----------------------------------------------------------------------------
const QString InsertTransformationPhases::getFilterVersion() const
{
  QString version;
  QTextStream vStream(&version);
  vStream <<  SyntheticBuilding::Version::Major() << "." << SyntheticBuilding::Version::Minor() << "." << SyntheticBuilding::Version::Patch();
  return version;
}


// -----------------------------------------------------------------------------
//
// -----------------------------------------------------------------------------
const QString InsertTransformationPhases::getGroupName() const
{
  return SIMPL::FilterGroups::SyntheticBuildingFilters;
}


// -----------------------------------------------------------------------------
//
// -----------------------------------------------------------------------------
const QUuid InsertTransformationPhases::getUuid()
{
  return QUuid("{fd6da27d-0f2c-5c35-802f-7d6ce1ad0ca1}");
}

// -----------------------------------------------------------------------------
//
// -----------------------------------------------------------------------------
const QString InsertTransformationPhases::getSubGroupName() const
{
  return SIMPL::FilterSubGroups::PackingFilters;
}


// -----------------------------------------------------------------------------
//
// -----------------------------------------------------------------------------
const QString InsertTransformationPhases::getHumanLabel() const
{
  return "Insert Transformation Phases";
}
