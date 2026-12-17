// Adapted for the RMS-XR HoloLens client.
using System.Collections;
using System.Collections.Generic;
using UnityEngine;
using System;
using System.IO;

//
// Copyright (c) 2017 Vulcan, Inc. All rights reserved.
// Licensed under the Apache 2.0 license. See LICENSE file in the project root for full license information.
//

using UnityEngine.UI;
using System.Net.Sockets;
using System.Threading;
using Microsoft.MixedReality.Toolkit.Examples.Demos;
using Microsoft.MixedReality.Toolkit.UI;
using TMPro;

public class CamEvent : MonoBehaviour
{
    public Renderer meshRenderer;
    public TextMeshPro displaytxt;
    Texture2D image_texture;


    void Start()
    {
        image_texture = new Texture2D(640, 480, TextureFormat.BGRA32, false);
    }

    public void SetResolution(int width, int height)
    {
        transform.localScale = new Vector3(0.4f, 0.4f * height / width);

        var texture = new Texture2D(width, height, TextureFormat.BGRA32, false);
        image_texture = new Texture2D(width, height, TextureFormat.BGRA32, false);
        meshRenderer.sharedMaterial.mainTexture = texture;
    }

    public void SetBytes(byte[] image)
    {
        if (meshRenderer.GetComponent<Renderer>().enabled == true)
        {
            var texture = meshRenderer.sharedMaterial.mainTexture as Texture2D;
            texture.LoadRawTextureData(image); //TODO: Should be able to do this: texture.LoadRawTextureData(pointerToImage, 1280 * 720 * 4);
            texture.Apply();
        }

        image_texture.LoadRawTextureData(image);
    }

    public Texture2D GetImageTexture()
    {
        return image_texture;
    }
}
