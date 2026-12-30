class RLMMAssignMaterials extends BrushBuilder;

event bool Build()
{
    local WorldInfo WI;
    local Actor A;
    local StaticMeshComponent Mesh;
    local int i;

    WI = class'Engine'.static.GetCurrentWorldInfo();
    foreach WI.AllActors(class'Actor', A)
        foreach A.ComponentList(class'StaticMeshComponent', Mesh)
            for (i = 0; i < Mesh.GetNumElements(); ++i)
                if (Mesh.GetMaterial(i) != None)
                    Mesh.SetMaterial(i, Mesh.GetMaterial(i));
    return false;
}

defaultproperties
{
    BitmapFilename="DownArrowBlue"
    ToolTip="Assign package materials to all placed meshes"
}
