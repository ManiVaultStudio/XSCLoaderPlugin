// SPDX-License-Identifier: LGPL-3.0-or-later
// Copyright (C) 2026 BioVault

#include <PointData/storage/interface/PointDataAccess.h>

#include <gtest/gtest.h>

#include <memory>
#include <vector>

TEST(StreamingPointDataApi, viewDescribesRowMajorStridedPayload)
{
    auto payload = std::make_shared<std::vector<float>>(std::initializer_list<float>{ 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f });
    PointDataAccessView view;
    view.data = payload->data();
    view.rows = 2;
    view.columns = 3;
    view.rowStrideBytes = 3 * sizeof(float);
    view.elementTypeIndex = 0;
    view.elementSizeBytes = sizeof(float);
    view.lifetime = std::shared_ptr<const void>(payload, payload->data());

    ASSERT_TRUE(view);
    EXPECT_EQ(view.rowStrideBytes, 3 * sizeof(float));
    EXPECT_EQ(reinterpret_cast<const float*>(view.rowData(0))[2], 3.0f);
    EXPECT_EQ(reinterpret_cast<const float*>(view.rowData(1))[0], 4.0f);
}

TEST(StreamingPointDataApi, retainedViewKeepsItsPayloadAlive)
{
    PointDataAccessView retainedView;
    {
        auto payload = std::make_shared<std::vector<float>>(std::initializer_list<float>{ 7.0f, 8.0f });
        retainedView.data = payload->data();
        retainedView.rows = 1;
        retainedView.columns = 2;
        retainedView.rowStrideBytes = 2 * sizeof(float);
        retainedView.elementSizeBytes = sizeof(float);
        retainedView.lifetime = std::shared_ptr<const void>(payload, payload->data());
    }

    ASSERT_TRUE(retainedView);
    EXPECT_EQ(reinterpret_cast<const float*>(retainedView.rowData(0))[1], 8.0f);
}