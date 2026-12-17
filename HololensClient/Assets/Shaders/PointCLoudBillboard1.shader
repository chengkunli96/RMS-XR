// Upgrade NOTE: replaced 'mul(UNITY_MATRIX_MVP,*)' with 'UnityObjectToClipPos(*)'

Shader "Custom/Point Cloud Billboard 1"
{
	Properties
	{
		_PointSize("PointSize", Range(0, 0.1)) = 0.0005
		_PosShift("PosShift", Vector) = (0, 0, 0, 0)
		_Scale("Scale", float) = 1
	}

		SubShader
	{
		Pass
		{
			Tags{ "RenderType" = "Opaque" }
			LOD 200

			CGPROGRAM
	#pragma target 5.0
	#pragma vertex VS_Main
	#pragma fragment FS_Main
	#pragma geometry GS_Main
	#include "UnityCG.cginc"

		// **************************************************************
		// Data structures												*
		// **************************************************************
		struct appdata
		{
			float4 vertex : POSITION;
			float4 col : COLOR;
			uint vertexId : SV_VertexID;
			UNITY_VERTEX_INPUT_INSTANCE_ID
		};

		struct GS_INPUT
		{
			float4	pos		: POSITION;
			float4	col		: COLOR;
			UNITY_VERTEX_INPUT_INSTANCE_ID
		};

		struct FS_INPUT
		{
			float4	pos		: POSITION;
			float4  col		: COLOR;
			UNITY_VERTEX_INPUT_INSTANCE_ID
			UNITY_VERTEX_OUTPUT_STEREO
		};


		// **************************************************************
		// Vars															*
		// **************************************************************

		float _PointSize;
		float _Scale;
		float _PosShift;

		// **************************************************************
		// Shader Programs												*
		// **************************************************************

		// Vertex Shader ------------------------------------------------
		GS_INPUT VS_Main(appdata v)
		{
			GS_INPUT output;

			UNITY_INITIALIZE_OUTPUT(GS_INPUT, output);
			UNITY_SETUP_INSTANCE_ID(v);
			UNITY_TRANSFER_INSTANCE_ID(v, output);

			//output.pos = mul(unity_ObjectToWorld, v.vertex);
			//output.pos = UnityObjectToClipPos(v.vertex);
			output.pos = v.vertex;
			output.col = v.col;

			return output;
		}

		// Geometry Shader -----------------------------------------------------
		[maxvertexcount(4)]
		void GS_Main(point GS_INPUT p[1], inout TriangleStream<FS_INPUT> triStream)
		{
			float3 up = float3(0, 1, 0);
			float3 look = _WorldSpaceCameraPos - p[0].pos;
			look.y = 0;
			look = normalize(look);
			float3 right = cross(up, look);

			float halfS = 0.5f * _PointSize;

			float4 v[4];
			v[0] = float4(p[0].pos + halfS * right - halfS * up, 1.0f);
			v[1] = float4(p[0].pos + halfS * right + halfS * up, 1.0f);
			v[2] = float4(p[0].pos - halfS * right - halfS * up, 1.0f);
			v[3] = float4(p[0].pos - halfS * right + halfS * up, 1.0f);

			FS_INPUT pIn;

			UNITY_INITIALIZE_OUTPUT(FS_INPUT, pIn);
			UNITY_SETUP_INSTANCE_ID(p[0]);
			UNITY_TRANSFER_INSTANCE_ID(p[0], pIn);
			UNITY_INITIALIZE_VERTEX_OUTPUT_STEREO(pIn);

			pIn.pos = UnityObjectToClipPos(v[0]);
			pIn.col = p[0].col;
			triStream.Append(pIn);

			pIn.pos = UnityObjectToClipPos(v[1]);
			pIn.col = p[0].col;
			triStream.Append(pIn);

			pIn.pos = UnityObjectToClipPos(v[2]);
			pIn.col = p[0].col;
			triStream.Append(pIn);

			pIn.pos = UnityObjectToClipPos(v[3]);
			pIn.col = p[0].col;
			triStream.Append(pIn);
		}

		// Fragment Shader -----------------------------------------------
		float4 FS_Main(FS_INPUT input) : COLOR
		{
			UNITY_SETUP_STEREO_EYE_INDEX_POST_VERTEX(input);
			return input.col;
		}

		ENDCG
	}
	}
}
