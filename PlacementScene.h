#pragma once

#include "Scene.h"

class SceneManager;

class PlacementScene : public Scene
{
private:
    SceneManager* sceneManager;

public:
    PlacementScene(SceneManager* manager);
    ~PlacementScene();

    void Enter(const RECT& rt) override;
    void Finish() override;
    void Update(DeltaTime deltaTime) override;
    void Render(HDC hDC) override;
    void OnMouseDown(int x, int y) override;
};
