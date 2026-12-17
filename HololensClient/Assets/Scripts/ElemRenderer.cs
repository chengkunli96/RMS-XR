// This script should attach into a mesh prefab.
// This file tell us how to build a mesh instance and malloc a space for it.

using UnityEngine;
using System.Collections;
using System.Collections.Generic;

public class ElemRenderer : MonoBehaviour {
    // generate one mesh object for rendering
    Mesh mesh;
    MeshRenderer mr;

    private void Awake()
    {
        mr = GetComponent<MeshRenderer>();
    }

    public void InitialMesh(int imgw, int imgh)
    {
        MallocMesh(imgw, imgh);
    }

    public void UpdateMesh(Vector3[] vertices, Color[] colors)
    {
        mesh.vertices = vertices;
        mesh.colors = colors;
    }

    public void UpdatePointSize(float pointSize)
    {
        mr.material.SetFloat("_PointSize", pointSize);
    }

    void MallocMesh(int imgw, int imgh)
    {
        // assgin a ram space for the mesh
        int nPoints = imgw * imgh;
        Vector3[] meshPoints = new Vector3[nPoints];
        int[] meshIndices = new int[nPoints];
        Color[] meshColors = new Color[nPoints];
        Vector2[] uvs = new Vector2[nPoints];

        int count = 0;
        for (int i = 0; i < imgw; i++)
        {
            for (int j = 0; j < imgh; j++)
            {
                uvs[count] = new Vector2(i / imgw, j / imgh);
                meshPoints[count] = new Vector3(0, 0, 0.2f);
                meshColors[count] = Color.black;
                meshIndices[count] = count;
                count += 1;

            }
        }

        if (mesh != null)
            Destroy(mesh);
        mesh = new Mesh();
        mesh.indexFormat = UnityEngine.Rendering.IndexFormat.UInt32;
        mesh.vertices = meshPoints;
        mesh.colors = meshColors;
        mesh.SetIndices(meshIndices, MeshTopology.Points, 0);
        //mesh.SetUVs(0, uvs);
        GetComponent<MeshFilter>().mesh = mesh;  //instantiate the mesh
    }

}
